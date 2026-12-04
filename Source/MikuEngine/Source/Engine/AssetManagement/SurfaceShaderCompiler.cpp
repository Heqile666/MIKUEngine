#include "mikupch.h"
#include "SurfaceShaderCompiler.h"
#include "AssetFileExtensions.h"
#include "SurfaceShaderReflection.h"
#include "Engine/Project/ProjectDescriptor.h"
#include "Foundation/IO/TextFile.h"
#include "Foundation/IO/Sha256.h"
#include <windows.h>
#include <wrl.h>
#include <oaidl.h>
#include <dxcapi.h>
#include <fstream>
#include <limits>

namespace MIKU
{
    namespace fs = std::filesystem;
    using Microsoft::WRL::ComPtr;

    namespace
    {
        struct CompilerModule
        {
            HMODULE compiler = nullptr;
            HMODULE validator = nullptr;
            ~CompilerModule()
            {
                if (compiler) { FreeLibrary(compiler); }
                if (validator) { FreeLibrary(validator); }
            }
        };

        bool Inside(const fs::path& path, const fs::path& root)
        {
            const fs::path relative = path.lexically_relative(root);
            return !relative.empty() && !relative.has_root_path() && *relative.begin() != "..";
        }

        // All includes are read through DXC's include interface, including transitive project headers.
        class SurfaceIncludes final : public Microsoft::WRL::RuntimeClass<
            Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, IDxcIncludeHandler>
        {
        public:
            SurfaceIncludes(IDxcLibrary* library, fs::path content, fs::path engine, fs::path source,
                            const std::string* mainText, std::vector<fs::path>* projectSources)
                : library(library), contentRoot(std::move(content)), engineIncludes(std::move(engine)),
                  mainFile(std::move(source)), mainText(mainText), projectSources(projectSources) {}

            HRESULT STDMETHODCALLTYPE LoadSource(LPCWSTR filename, IDxcBlob** blob) override
            {
                if (!filename || !blob) { return E_INVALIDARG; }
                *blob = nullptr;
                const fs::path requested(filename);
                std::error_code ec;
                const fs::path path = fs::canonical(requested.is_absolute() ? requested : mainFile.parent_path() / requested, ec);
                if (ec || (!Inside(path, contentRoot) && !Inside(path, engineIncludes))) { return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND); }
                ComPtr<IDxcBlobEncoding> source;
                UINT32 encoding = DXC_CP_UTF8;
                HRESULT status;
                if (mainText && path == mainFile)
                {
                    if (mainText->size() > UINT32_MAX) { return E_INVALIDARG; }
                    status = library->CreateBlobWithEncodingOnHeapCopy(mainText->data(), static_cast<UINT32>(mainText->size()),
                                                                       encoding, &source);
                }
                else { status = library->CreateBlobFromFile(path.c_str(), &encoding, &source); }
                if (FAILED(status)) { return status; }
                if (projectSources && Inside(path, contentRoot) && std::find(projectSources->begin(), projectSources->end(), path) == projectSources->end())
                { projectSources->push_back(path); }
                *blob = source.Detach();
                return S_OK;
            }
        private:
            ComPtr<IDxcLibrary> library;
            fs::path contentRoot, engineIncludes, mainFile;
            const std::string* mainText;
            std::vector<fs::path>* projectSources;
        };

        std::string ParameterAccessors(const ShaderParameterLayout& layout)
        {
            std::ostringstream output;
            for (const ShaderParameter& parameter : layout.parameters)
            {
                const ShaderParameterType type = parameter.defaultValue.type;
                if (type == ShaderParameterType::Texture2D)
                {
                    output << "Texture2D<float4> Get" << parameter.name << "() { Texture2D<float4> result = "
                           << SurfaceParameterReadExpression(parameter) << "; return result; }\n";
                }
                else
                {
                    output << ShaderParameterTypeName(type) << " Get" << parameter.name << "() { return "
                           << SurfaceParameterReadExpression(parameter) << "; }\n";
                }
            }
            return output.str();
        }

        bool GetCompilerResult(HRESULT call, IDxcOperationResult* result, ComPtr<IDxcBlob>& output,
                               const fs::path& source, std::string* error)
        {
            HRESULT status = E_FAIL;
            if (SUCCEEDED(call) && result && SUCCEEDED(result->GetStatus(&status)) && SUCCEEDED(status) &&
                SUCCEEDED(result->GetResult(&output)) && output) { return true; }
            std::string diagnostic = "DXC failed for " + source.u8string();
            ComPtr<IDxcBlobEncoding> messages;
            if (result && SUCCEEDED(result->GetErrorBuffer(&messages)) && messages && messages->GetBufferSize())
            {
                std::string detail(static_cast<const char*>(messages->GetBufferPointer()), messages->GetBufferSize());
                while (!detail.empty() && detail.back() == '\0') { detail.pop_back(); }
                diagnostic += "\n" + detail;
            }
            return Log::Error(diagnostic, error);
        }

        std::string HashSource(const std::string& options, IDxcBlob& source)
        {
            // A digest includes compiler options, version, generated accessors and every expanded include.
            return Sha256({options, std::string_view(static_cast<const char*>(source.GetBufferPointer()), source.GetBufferSize())});
        }
        struct SurfaceTranslation
        {
            CompilerModule module;
            ComPtr<IDxcCompiler> compiler;
            ComPtr<IDxcLibrary> library;
            ComPtr<IDxcBlob> expanded;
            DxcCreateInstanceProc create = nullptr;
            fs::path runtime, includes;

            bool Initialize(const fs::path& shaderLibrary, const fs::path& source, std::string* error)
            {
                const auto fail = [&](const std::string& message) { return Log::Error(message + ": " + source.u8string(), error); };
                std::error_code ec;
                fs::path directory = shaderLibrary;
                if (directory.empty())
                {
                    std::array<wchar_t, 32768> executable{};
                    const DWORD length = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
                    if (!length || length >= executable.size()) { return fail("Cannot locate the packaged shader library"); }
                    directory = fs::path(executable.data()).parent_path() / "Shaders";
                }
                runtime = fs::canonical(directory / "Compiler", ec);
                if (ec) { return fail("Missing packaged DXC runtime in " + directory.u8string()); }
                includes = fs::canonical(directory / "Include", ec);
                if (ec) { return fail("Missing mesh shader headers in " + directory.u8string()); }
                const DWORD flags = LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32;
                module.validator = LoadLibraryExW((runtime / "dxil.dll").c_str(), nullptr, flags);
                module.compiler = LoadLibraryExW((runtime / "dxcompiler.dll").c_str(), nullptr, flags);
                if (!module.validator || !module.compiler) { return fail("Cannot load the packaged DXC runtime"); }
                create = reinterpret_cast<DxcCreateInstanceProc>(GetProcAddress(module.compiler, "DxcCreateInstance"));
                if (!create || FAILED(create(CLSID_DxcCompiler, IID_PPV_ARGS(&compiler))) ||
                    FAILED(create(CLSID_DxcLibrary, IID_PPV_ARGS(&library)))) { return fail("Cannot initialize DXC"); }
                return true;
            }

            bool Preprocess(const ShaderAsset& shader, const fs::path& source, const fs::path& contentRoot,
                            std::vector<fs::path>* projectSources, std::string* error, bool authorBindings = false)
            {
                const std::string* mainText = shader.standalone
                    ? (authorBindings ? &shader.standalone->authored : &shader.standalone->bindless) : nullptr;
                const std::string unit = "#include \"" + (includes / "MeshSurface.hlsli").generic_u8string() + "\"\n" +
                    (shader.standalone ? std::string{} : ParameterAccessors(shader.layout)) +
                    "#include \"" + source.generic_u8string() + "\"\n";
                ComPtr<IDxcBlobEncoding> wrapper;
                if (unit.size() > UINT32_MAX || FAILED(library->CreateBlobWithEncodingFromPinned(unit.data(),
                    static_cast<UINT32>(unit.size()), DXC_CP_UTF8, &wrapper)))
                { return Log::Error("Cannot prepare mesh shader source: " + source.u8string(), error); }
                const fs::path folder = source.parent_path();
                const wchar_t* args[] = {L"-T", L"ps_6_6", L"-HV", L"2021", L"-I", includes.c_str(), L"-I", folder.c_str()};
                ComPtr<SurfaceIncludes> handler = Microsoft::WRL::Make<SurfaceIncludes>(library.Get(), contentRoot, includes, source, mainText, projectSources);
                ComPtr<IDxcOperationResult> result;
                const HRESULT call = compiler->Preprocess(wrapper.Get(), source.c_str(), args, static_cast<UINT32>(std::size(args)),
                                                          nullptr, 0, handler.Get(), &result);
                return GetCompilerResult(call, result.Get(), expanded, source, error);
            }

            bool Compile(IDxcBlob* input, const fs::path& source, const std::string& entryName,
                         ComPtr<IDxcBlob>& program, std::string* error)
            {
                ComPtr<IDxcOperationResult> result;
                const wchar_t* args[] = {L"-HV", L"2021", L"-WX", L"-O3"};
                const fs::path entry = fs::u8path(entryName);
                const HRESULT call = compiler->Compile(input, source.c_str(), entry.c_str(), L"ps_6_6", args,
                    static_cast<UINT32>(std::size(args)), nullptr, 0, nullptr, &result);
                return GetCompilerResult(call, result.Get(), program, source, error);
            }

            bool CheckAuthorBindings(const ShaderAsset& shader, const fs::path& source, const fs::path& contentRoot, std::string* error)
            {
                if (!Preprocess(shader, source, contentRoot, nullptr, error, true)) { return false; }
                ComPtr<IDxcBlob> program;
                if (!Compile(expanded.Get(), source, shader.entry, program, error)) { return false; }
                ComPtr<IDxcContainerReflection> reflection;
                if (FAILED(create(CLSID_DxcContainerReflection, IID_PPV_ARGS(&reflection))))
                { return Log::Error("Cannot initialize DXIL reflection: " + source.u8string(), error); }
                return ValidateSurfaceShaderReflection(*reflection.Get(), *program.Get(), shader.layout, source, error);
            }
        };

        fs::path ResolveSource(const ShaderAsset& shader, const fs::path& descriptor, const fs::path& contentRoot, std::string* error)
        {
            std::error_code ec;
            const fs::path source = fs::canonical(descriptor.parent_path() / shader.source, ec);
            if (!ec && Inside(source, contentRoot) && fs::is_regular_file(source, ec)) { return source; }
            Log::Error("Expected an HLSL source inside project Content for " + descriptor.u8string(), error);
            return {};
        }
    }

    bool CollectSurfaceShaderSources(const ShaderAsset& shader, const fs::path& descriptor, const fs::path& contentRoot,
                                     const fs::path& shaderLibrary, std::vector<fs::path>& files, std::string* error)
    {
        const fs::path source = ResolveSource(shader, descriptor, contentRoot, error);
        if (source.empty()) { return false; }
        std::ifstream input(source, std::ios::binary);
        if (!input) { return Log::Error("Cannot read shader source: " + source.u8string(), error); }
        // Most mesh shaders only consume the generated API and have no include directives.
        input.ignore((std::numeric_limits<std::streamsize>::max)(), '#');
        if (input.bad()) { return Log::Error("Cannot read shader source: " + source.u8string(), error); }
        if (input.eof())
        {
            if (std::find(files.begin(), files.end(), source) == files.end()) { files.push_back(source); }
            return true;
        }
        SurfaceTranslation translation;
        return translation.Initialize(shaderLibrary, source, error) && translation.Preprocess(shader, source, contentRoot, &files, error);
    }

    fs::path CompileSurfaceShader(const ShaderAsset& shader, const fs::path& descriptor, const fs::path& contentRoot,
                                  const fs::path& shaderLibrary, std::string* error)
    {
        const auto fail = [&](const std::string& message) { Log::Error(message + ": " + descriptor.u8string(), error); return fs::path{}; };
        const fs::path source = ResolveSource(shader, descriptor, contentRoot, error);
        if (source.empty()) { return {}; }
        SurfaceTranslation translation;
        if (!translation.Initialize(shaderLibrary, source, error) || !translation.Preprocess(shader, source, contentRoot, nullptr, error)) { return {}; }
        ComPtr<IDxcBlob> finalInput = translation.expanded;
        std::error_code ec;
        const fs::file_time_type compilerVersion = fs::last_write_time(translation.runtime / "dxcompiler.dll", ec);
        if (ec) { return fail("Cannot identify DXC compiler"); }
        const std::string mode = shader.standalone ? "standalone-reflected-v1|" : "";
        const std::string key = HashSource(mode + "ps_6_6|-HV 2021|-O3|-WX|" + shader.entry + "|" +
                                            std::to_string(compilerVersion.time_since_epoch().count()) + "\n", *finalInput.Get());
        if (key.empty()) { return fail("Cannot hash preprocessed shader"); }
        const std::optional<ProjectDescriptor> project = ProjectDescriptor::FindOwner(descriptor);
        const fs::path directory = (project ? project->rootDirectory : contentRoot.parent_path()) / "Saved" / "ShaderCache";
        fs::create_directories(directory, ec);
        if (ec) { return fail("Cannot create shader cache in " + directory.u8string() + " (" + ec.message() + ")"); }
        const fs::path artifact = directory / (key + AssetFileExtensions::ShaderBytecode);
        if (fs::is_regular_file(artifact, ec)) { return artifact; }
        if (shader.standalone && !translation.CheckAuthorBindings(shader, source, contentRoot, error)) { return {}; }
        ComPtr<IDxcBlob> program;
        if (!translation.Compile(finalInput.Get(), source, shader.entry, program, error)) { return {}; }
        const std::string bytecode(static_cast<const char*>(program->GetBufferPointer()), program->GetBufferSize());
        if (!WriteTextFileAtomically(artifact, bytecode, error)) { return {}; }
        return artifact;
    }
}
