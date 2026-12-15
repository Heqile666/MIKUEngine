#include "mikupch.h"
#include "Rendering/ShaderCompiler/ShaderCompilerModule.h"
#include "SurfaceShaderReflection.h"
#include <windows.h>
#include <wrl.h>
#include <oaidl.h>
#include <dxcapi.h>
#include <array>

namespace MIKU
{
    namespace fs = std::filesystem;
    using Microsoft::WRL::ComPtr;

    namespace
    {
        struct DxcLibraries
        {
            HMODULE compiler = nullptr;
            HMODULE validator = nullptr;
            ~DxcLibraries()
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

        // All includes are read through DXC's include interface, including transitive headers.
        class SourceIncludes final : public Microsoft::WRL::RuntimeClass<
            Microsoft::WRL::RuntimeClassFlags<Microsoft::WRL::ClassicCom>, IDxcIncludeHandler>
        {
        public:
            SourceIncludes(IDxcLibrary* library, fs::path sourceRoot, fs::path engineIncludes, fs::path mainFile,
                           const std::string* mainText, std::vector<fs::path>* sourceDependencies)
                : library(library), sourceRoot(std::move(sourceRoot)), engineIncludes(std::move(engineIncludes)),
                  mainFile(std::move(mainFile)), mainText(mainText), sourceDependencies(sourceDependencies) {}

            HRESULT STDMETHODCALLTYPE LoadSource(LPCWSTR filename, IDxcBlob** blob) override
            {
                if (!filename || !blob) { return E_INVALIDARG; }
                *blob = nullptr;
                const fs::path requested(filename);
                std::error_code ec;
                const fs::path path = fs::canonical(requested.is_absolute() ? requested : mainFile.parent_path() / requested, ec);
                if (ec || (!Inside(path, sourceRoot) && !Inside(path, engineIncludes))) { return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND); }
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
                if (sourceDependencies && Inside(path, sourceRoot) &&
                    std::find(sourceDependencies->begin(), sourceDependencies->end(), path) == sourceDependencies->end())
                { sourceDependencies->push_back(path); }
                *blob = source.Detach();
                return S_OK;
            }
        private:
            ComPtr<IDxcLibrary> library;
            fs::path sourceRoot, engineIncludes, mainFile;
            const std::string* mainText;
            std::vector<fs::path>* sourceDependencies;
        };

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

    }

    struct ShaderCompiler::Impl
    {
        DxcLibraries module; // Keep the DLLs loaded until all DXC objects have been released.
        ComPtr<IDxcCompiler> compiler;
        ComPtr<IDxcLibrary> library;
        DxcCreateInstanceProc create = nullptr;
        ShaderCompileInput input;
        fs::path runtime;
        fs::path includes;
        std::wstring profile;

        bool Initialize(const fs::path& shaderLibrary, std::string* error)
        {
            fs::path directory = shaderLibrary;
            if (directory.empty())
            {
                std::array<wchar_t, 32768> executable{};
                const DWORD length = GetModuleFileNameW(nullptr, executable.data(), static_cast<DWORD>(executable.size()));
                if (!length || length >= executable.size())
                { return Log::Error("Cannot locate the packaged shader library: " + input.sourceFile.u8string(), error); }
                directory = fs::path(executable.data()).parent_path() / "Shaders";
            }
            std::error_code ec;
            runtime = fs::canonical(directory / "Compiler", ec);
            if (ec) { return Log::Error("Missing packaged DXC runtime in " + directory.u8string(), error); }
            includes = fs::canonical(directory / "Include", ec);
            if (ec) { return Log::Error("Missing shader headers in " + directory.u8string(), error); }
            const DWORD flags = LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32;
            module.validator = LoadLibraryExW((runtime / "dxil.dll").c_str(), nullptr, flags);
            module.compiler = LoadLibraryExW((runtime / "dxcompiler.dll").c_str(), nullptr, flags);
            if (!module.validator || !module.compiler)
            { return Log::Error("Cannot load the packaged DXC runtime: " + runtime.u8string(), error); }
            create = reinterpret_cast<DxcCreateInstanceProc>(GetProcAddress(module.compiler, "DxcCreateInstance"));
            if (!create || FAILED(create(CLSID_DxcCompiler, IID_PPV_ARGS(&compiler))) ||
                FAILED(create(CLSID_DxcLibrary, IID_PPV_ARGS(&library))))
            { return Log::Error("Cannot initialize DXC: " + runtime.u8string(), error); }
            return true;
        }

        bool MakeSourceBlob(const std::string& text, ComPtr<IDxcBlobEncoding>& blob, std::string* error)
        {
            if (text.size() > UINT32_MAX || FAILED(library->CreateBlobWithEncodingFromPinned(text.data(),
                static_cast<UINT32>(text.size()), DXC_CP_UTF8, &blob)))
            {
                return Log::Error("Cannot prepare shader source: " + input.sourceFile.u8string(), error);
            }
            return true;
        }

        bool CompileBlob(const std::string& expandedSource, const std::string& entryName,
            ComPtr<IDxcBlob>& program, std::string* error)
        {
            ComPtr<IDxcBlobEncoding> source;
            if (!MakeSourceBlob(expandedSource, source, error)) { return false; }
            ComPtr<IDxcOperationResult> result;
            const wchar_t* args[] = {L"-HV", L"2021", L"-WX", L"-O3"};
            const std::wstring entry = fs::u8path(entryName).wstring();
            const HRESULT call = compiler->Compile(source.Get(), input.sourceFile.c_str(), entry.c_str(),
                profile.c_str(), args, static_cast<UINT32>(std::size(args)), nullptr, 0, nullptr, &result);
            return GetCompilerResult(call, result.Get(), program, input.sourceFile, error);
        }
    };

    ShaderCompiler::ShaderCompiler(std::unique_ptr<Impl> implementation) : impl(std::move(implementation)) {}
    ShaderCompiler::~ShaderCompiler() = default;

    std::unique_ptr<ShaderCompiler> ShaderCompiler::Open(const ShaderCompileInput& input,
        const fs::path& shaderLibrary, std::string* error)
    {
        std::unique_ptr<Impl> implementation = std::make_unique<Impl>();
        implementation->input = input;
        implementation->profile = fs::u8path(input.targetProfile).wstring();
        if (!implementation->Initialize(shaderLibrary, error)) { return nullptr; }
        return std::unique_ptr<ShaderCompiler>(new ShaderCompiler(std::move(implementation)));
    }

    const fs::path& ShaderCompiler::GetIncludeDirectory() const { return impl->includes; }

    bool ShaderCompiler::GetCompilationSignature(const std::string& entry, std::string& signature, std::string* error) const
    {
        std::error_code ec;
        const fs::file_time_type version = fs::last_write_time(impl->runtime / "dxcompiler.dll", ec);
        if (ec) { return Log::Error("Cannot identify DXC compiler: " + impl->runtime.u8string(), error); }
        signature = impl->input.targetProfile + "|-HV 2021|-O3|-WX|" + entry + "|" +
            std::to_string(version.time_since_epoch().count()) + "\n";
        return true;
    }

    bool ShaderCompiler::Preprocess(const std::string& translationUnit, const std::string* sourceOverride,
        std::string* expandedSource, std::vector<fs::path>* sourceDependencies, std::string* error)
    {
        ComPtr<IDxcBlobEncoding> wrapper;
        if (!impl->MakeSourceBlob(translationUnit, wrapper, error)) { return false; }
        const fs::path& source = impl->input.sourceFile;
        const fs::path folder = source.parent_path();
        const fs::path publicHeaders = impl->includes / "Public";
        const wchar_t* args[] = {L"-T", impl->profile.c_str(), L"-HV", L"2021",
            L"-I", impl->includes.c_str(), L"-I", publicHeaders.c_str(), L"-I", folder.c_str()};
        ComPtr<SourceIncludes> handler = Microsoft::WRL::Make<SourceIncludes>(impl->library.Get(), impl->input.sourceRoot,
            impl->includes, source, sourceOverride, sourceDependencies);
        ComPtr<IDxcOperationResult> result;
        const HRESULT call = impl->compiler->Preprocess(wrapper.Get(), source.c_str(), args, static_cast<UINT32>(std::size(args)),
                                                        nullptr, 0, handler.Get(), &result);
        ComPtr<IDxcBlob> expanded;
        if (!GetCompilerResult(call, result.Get(), expanded, source, error)) { return false; }
        if (expandedSource) { expandedSource->assign(static_cast<const char*>(expanded->GetBufferPointer()), expanded->GetBufferSize()); }
        return true;
    }

    bool ShaderCompiler::HasDxilProgram(const fs::path& artifact) const
    {
        // Ask DXC to check the container and its part table before accepting a disk cache hit.
        std::error_code ec;
        if (!fs::is_regular_file(artifact, ec)) { return false; }
        ComPtr<IDxcBlobEncoding> blob;
        ComPtr<IDxcContainerReflection> reflection;
        UINT32 part = 0;
        return SUCCEEDED(impl->library->CreateBlobFromFile(artifact.c_str(), nullptr, &blob)) && blob &&
            SUCCEEDED(impl->create(CLSID_DxcContainerReflection, IID_PPV_ARGS(&reflection))) &&
            SUCCEEDED(reflection->Load(blob.Get())) &&
            SUCCEEDED(reflection->FindFirstPartKind(DXC_PART_DXIL, &part));
    }

    bool ShaderCompiler::Compile(const std::string& expandedSource, const std::string& entry,
        std::string& bytecode, std::string* error)
    {
        ComPtr<IDxcBlob> program;
        if (!impl->CompileBlob(expandedSource, entry, program, error)) { return false; }
        bytecode.assign(static_cast<const char*>(program->GetBufferPointer()), program->GetBufferSize());
        return true;
    }

    bool ShaderCompiler::ReflectParameters(const std::string& expandedSource, const std::string& entry,
        const ShaderParameterLayout& layout, ShaderParameterUsage& usage, std::string* error)
    {
        ComPtr<IDxcBlob> program;
        if (!impl->CompileBlob(expandedSource, entry, program, error)) { return false; }
        ComPtr<IDxcContainerReflection> reflection;
        if (FAILED(impl->create(CLSID_DxcContainerReflection, IID_PPV_ARGS(&reflection))))
        { return Log::Error("Cannot initialize DXIL reflection: " + impl->input.sourceFile.u8string(), error); }
        return ValidateSurfaceShaderReflection(*reflection.Get(), *program.Get(), layout, usage, impl->input.sourceFile, error);
    }
}
