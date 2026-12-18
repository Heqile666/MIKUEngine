#include "mikupch.h"
#include "HlslSource.h"
#include "Foundation/IO/RelativePath.h"
#include <cmath>
#include "Foundation/Log/Log.h"
#include <charconv>
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>

namespace MIKU
{
    namespace
    {
        bool ReadSource(const std::filesystem::path& file, std::string& text)
        {
            std::ifstream stream(file, std::ios::binary);
            if (!stream) { return false; }
            std::ostringstream bytes;
            bytes << stream.rdbuf();
            if (stream.bad()) { return false; }
            text = bytes.str();
            if (text.compare(0, 3, "\xef\xbb\xbf") == 0) { text.erase(0, 3); }
            return true;
        }

        bool Letter(char c) { return c == '_' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
        bool Digit(char c) { return c >= '0' && c <= '9'; }

        // Only declarations at file scope are imported. Strings, comments and preprocessor
        // lines must never contribute punctuation or names to the HLSL declaration scanner.
        std::vector<std::string_view> Tokenize(std::string_view text)
        {
            std::vector<std::string_view> tokens;
            for (std::size_t end = 0; end < text.size();)
            {
                const std::size_t start = end++;
                const char c = text[start];
                if (c == ' ' || c == '\r' || c == '\n' || c == '\t' || c == '\f' || c == '\v') { continue; }
                if (text.substr(start, 2) == "//")
                {
                    end = (std::min)(text.size(), text.find('\n', end));
                    continue;
                }
                if (text.substr(start, 2) == "/*")
                {
                    const std::size_t close = text.find("*/", end + 1);
                    end = close == text.npos ? text.size() : close + 2;
                    continue;
                }
                if (c == '#')
                {
                    do
                    {
                        end = (std::min)(text.size(), text.find('\n', end));
                        std::size_t last = end;
                        if (last > start && text[last - 1] == '\r') { --last; }
                        if (end == text.size() || last == start || text[last - 1] != '\\') { break; }
                        ++end;
                    } while (end < text.size());
                }
                else if (c == '"' || c == '\'')
                {
                    while (end < text.size())
                    {
                        const char next = text[end++];
                        if (next == c) { break; }
                        if (next == '\\' && end < text.size()) { ++end; }
                    }
                }
                else if (Letter(c)) { while (end < text.size() && (Letter(text[end]) || Digit(text[end]))) { ++end; } }
                else if (Digit(c) || (c == '.' && end < text.size() && Digit(text[end])))
                {
                    while (end < text.size() && (Digit(text[end]) || text[end] == '.')) { ++end; }
                    if (end < text.size() && (text[end] == 'e' || text[end] == 'E'))
                    {
                        ++end;
                        if (end < text.size() && (text[end] == '+' || text[end] == '-')) { ++end; }
                        while (end < text.size() && Digit(text[end])) { ++end; }
                    }
                    if (end < text.size() && (text[end] == 'f' || text[end] == 'F')) { ++end; }
                }
                tokens.push_back(text.substr(start, end - start));
            }
            return tokens;
        }

        struct TokenCursor
        {
            const std::vector<std::string_view>& tokens;
            std::size_t index = 0;

            std::string_view Peek() const { return index < tokens.size() ? tokens[index] : std::string_view{}; }
            bool Take(std::string_view token)
            {
                if (Peek() != token) { return false; }
                ++index;
                return true;
            }
            bool Number(float& value)
            {
                const bool negative = Take("-");
                if (!negative) { Take("+"); }
                std::string_view number = Peek();
                if (number.empty()) { return false; }
                if (number.back() == 'f' || number.back() == 'F') { number.remove_suffix(1); }
                const char* end = number.data() + number.size();
                const std::from_chars_result parsed = std::from_chars(number.data(), end, value);
                if (parsed.ec != std::errc{} || parsed.ptr != end || !std::isfinite(value)) { return false; }
                if (negative) { value = -value; }
                ++index;
                return true;
            }
        };

        // Only opt-in, unconditional declaration blocks participate in the shader
        // layout. Ordinary includes, macros and function bodies remain DXC's job.
        bool ExpandParameterFiles(const std::filesystem::path& file, const std::filesystem::path& includeRoot,
                                  HlslSource& source, std::string* error)
        {
            namespace fs = std::filesystem;
            const std::string& code = source.authored;
            if (code.find("@parameters") == std::string::npos) { return true; }
            std::error_code ec;
            const fs::path root = fs::canonical(includeRoot, ec);
            if (ec) { return Log::Error("Cannot resolve shader root for " + file.u8string(), error); }
            std::string expanded;
            std::size_t copied = 0;
            int conditional = 0;
            for (const auto token : Tokenize(code))
            {
                if (token.front() != '#') { continue; }
                const auto parts = Tokenize(token.substr(1));
                TokenCursor directive{parts};
                if (directive.Take("if") || directive.Take("ifdef") || directive.Take("ifndef")) { ++conditional; }
                else if (directive.Take("endif") && conditional) { --conditional; }
                else if (directive.Take("include") && token.find("// @parameters") != token.npos)
                {
                    const auto name = directive.Peek();
                    if (conditional || name.size() < 3 || name.front() != '"' || name.back() != '"' || parts.size() != 2)
                    { return Log::Error("Expected an unconditional quoted parameter include in " + file.u8string(), error); }
                    const auto path = fs::u8path(name.substr(1, name.size() - 2));
                    const auto include = fs::canonical(file.parent_path() / path, ec);
                    const auto relative = include.lexically_relative(root);
                    std::string fields;
                    if (ec || path.has_root_path() || include.extension() != ".hlsli" || relative.empty() ||
                        relative.has_root_path() || *relative.begin() == ".." || !ReadSource(include, fields))
                    { return Log::Error("Invalid shader parameter include: " + path.u8string(), error); }
                    for (const auto field : Tokenize(fields))
                    {
                        if (field.front() == '#' || field == "{" || field == "}")
                        { return Log::Error("Expected only parameter declarations in " + include.u8string(), error); }
                    }
                    const auto start = static_cast<std::size_t>(token.data() - code.data());
                    expanded.append(code, copied, start - copied);
                    expanded += "#line 1 \"" + include.generic_u8string() + "\"\n" + fields + "\n#line " +
                        std::to_string(1 + std::count(code.begin(), code.begin() + start, '\n')) +
                        " \"" + file.generic_u8string() + "\"";
                    copied = start + token.size();
                    source.parameterFiles.push_back(include);
                }
            }
            if (copied)
            {
                expanded.append(code, copied, code.size() - copied);
                source.authored.swap(expanded);
            }
            return true;
        }

        bool ReadDefault(TokenCursor& cursor, ShaderParameterValue& value)
        {
            if (IsShaderResourceParameter(value.type)) { return false; }
            const std::uint32_t width = ShaderParameterComponents(value.type);
            if (cursor.Take(ShaderParameterTypeName(value.type)))
            {
                if (!cursor.Take("(")) { return false; }
                for (std::uint32_t i = 0; i < width; ++i)
                {
                    if ((i && !cursor.Take(",")) || !cursor.Number(value.numbers[i])) { return false; }
                }
                return cursor.Take(")");
            }
            float component = 0;
            if (!cursor.Number(component)) { return false; }
            std::fill_n(value.numbers.begin(), width, component);
            return true;
        }

        struct MeshInputHint
        {
            std::optional<MeshInputKind> kind;
            std::string attribute;
            bool positionFromOffset = false;
        };

        bool ReadHints(std::string_view line, ShaderParameter& parameter, std::string& error, MeshInputHint* input = nullptr)
        {
            line = line.substr(0, line.find_first_of("\r\n"));
            const std::size_t start = line.find_first_not_of(" \t");
            if (start == line.npos || line.substr(start, 2) != "//") { return true; }
            const std::vector<std::string_view> tokens = Tokenize(line.substr(start + 2));
            TokenCursor cursor{tokens};
            while (cursor.Take("@"))
            {
                if (input && (cursor.Peek() == "vertexAttribute" || cursor.Peek() == "primitiveData" || cursor.Peek() == "instanceData"))
                {
                    if (input->kind) { error = "duplicate mesh input source for " + parameter.name; return false; }
                    if (cursor.Take("primitiveData")) { input->kind = MeshInputKind::PrimitiveData; }
                    else if (cursor.Take("instanceData")) { input->kind = MeshInputKind::InstanceData; }
                    else
                    {
                        ++cursor.index;
                        input->kind = MeshInputKind::VertexAttribute;
                        input->attribute = parameter.name;
                        if (cursor.Take("("))
                        {
                            const auto value = cursor.Peek();
                            const auto name = nlohmann::json::parse(value.begin(), value.end(), nullptr, false);
                            ++cursor.index;
                            if (cursor.Take(","))
                            {
                                if (parameter.defaultValue.type != ShaderParameterType::Float3 || !cursor.Take("positionFromOffset"))
                                { error = "expected positionFromOffset on a float3 attribute"; return false; }
                                input->positionFromOffset = true;
                            }
                            if (!name.is_string() || name.get_ref<const std::string&>().empty() || !cursor.Take(")"))
                            { error = "expected @vertexAttribute(\"name\")"; return false; }
                            input->attribute = name.get<std::string>();
                        }
                    }
                }
                else if (cursor.Take("range"))
                {
                    std::array<float, 2> range{};
                    if (parameter.range || IsShaderResourceParameter(parameter.defaultValue.type) ||
                        !cursor.Take("(") || !cursor.Number(range[0]) || !cursor.Take(",") ||
                        !cursor.Number(range[1]) || !cursor.Take(")") || range[0] >= range[1])
                    { error = "expected @range(min, max) on a numeric parameter"; return false; }
                    parameter.range = range;
                }
                else if (cursor.Take("srgb"))
                {
                    if (parameter.srgb || parameter.defaultValue.type != ShaderParameterType::Texture2D)
                    { error = "@srgb requires a Texture2D"; return false; }
                    parameter.srgb = true;
                }
                else if (cursor.Take("color"))
                {
                    if (parameter.color || (parameter.defaultValue.type != ShaderParameterType::Float3 &&
                                            parameter.defaultValue.type != ShaderParameterType::Float4))
                    { error = "@color requires a float3 or float4"; return false; }
                    parameter.color = true;
                }
                else if (cursor.Take("default"))
                {
                    if (parameter.defaultValue.type != ShaderParameterType::Texture2D ||
                        parameter.fallback != TextureFallback::White || !cursor.Take("("))
                    { error = "@default requires a single Texture2D fallback"; return false; }
                    if (cursor.Take("normal")) { parameter.fallback = TextureFallback::Normal; }
                    else if (cursor.Take("gray")) { parameter.fallback = TextureFallback::Gray; }
                    else if (cursor.Take("black")) { parameter.fallback = TextureFallback::Black; }
                    else { error = "expected @default(normal), @default(gray) or @default(black)"; return false; }
                    if (!cursor.Take(")")) { error = "expected ')' after texture fallback"; return false; }
                }
                else if (cursor.Peek() == "label" || cursor.Peek() == "group")
                {
                    std::string& field = cursor.Peek() == "label" ? parameter.displayName : parameter.group;
                    ++cursor.index;
                    if (!cursor.Take("(")) { error = "expected @label(\"name\") or @group(\"name\")"; return false; }
                    const std::string_view quoted = cursor.Peek();
                    const nlohmann::json label = nlohmann::json::parse(quoted.begin(), quoted.end(), nullptr, false);
                    ++cursor.index;
                    if (!field.empty() || !label.is_string() || !cursor.Take(")") || label.get_ref<const std::string&>().empty())
                    { error = "expected a nonempty label or group"; return false; }
                    field = label.get<std::string>();
                }
                else if (cursor.Take("choices"))
                {
                    if (!parameter.unsignedInteger || !parameter.choices.empty() || !cursor.Take("("))
                    { error = "expected @choices on uint"; return false; }
                    do
                    {
                        const auto token = cursor.Peek();
                        if (token.empty()) { error = "empty choice"; return false; }
                        const auto name = nlohmann::json::parse(token.begin(), token.end(), nullptr, false);
                        if (!name.is_string()) { error = "expected quoted choice"; return false; }
                        parameter.choices.push_back(name.get<std::string>());
                        ++cursor.index;
                    } while (cursor.Take(","));
                    if (!cursor.Take(")") || parameter.choices.size() < 2) { error = "invalid choice list"; return false; }
                    parameter.range = {0.f, float(parameter.choices.size() - 1)};
                }
                else { error = "unknown shader parameter annotation"; return false; }
            }
            return true;
        }

        std::string SurfaceParameterReadExpression(const ShaderParameter& parameter)
        {
            const ShaderParameterType type = parameter.defaultValue.type;
            if (IsShaderResourceParameter(type))
            {
                return "ResourceDescriptorHeap[LoadSurfaceWord(" + std::to_string(parameter.byteOffset) + "u)]";
            }
            std::ostringstream code;
            code << ShaderParameterTypeName(type) << '(';
            for (std::uint32_t i = 0; i < ShaderParameterComponents(type); ++i)
            {
                if (i) { code << ", "; }
                code << "asfloat(LoadSurfaceWord(" << parameter.byteOffset + 4 * i << "u))";
            }
            code << ')';
            return code.str();
        }

        std::string BoundDeclaration(const ShaderParameter& parameter)
        {
            const ShaderParameterType type = parameter.defaultValue.type;
            const std::string spelling = std::string(ShaderParameterTypeName(type)) + (IsShaderTextureParameter(type) ? "<float4>" : "");
            return "static const " + spelling + " " + parameter.name + " = " + SurfaceParameterReadExpression(parameter) + ";";
        }

        bool EntryDefinition(TokenCursor cursor, std::string_view name = "PSMain")
        {
            if (!cursor.Take(name) || !cursor.Take("(")) { return false; }
            std::size_t parentheses = 1;
            while (parentheses && !cursor.Peek().empty())
            {
                if (cursor.Take("(")) { ++parentheses; }
                else if (cursor.Take(")")) { --parentheses; }
                else { ++cursor.index; }
            }
            if (cursor.Take(":")) { ++cursor.index; }
            return !parentheses && cursor.Take("{");
        }

        // A source annotation may occupy the line immediately above the declaration.
        std::string_view InputHintBefore(std::string_view text, size_t start)
        {
            const auto end = text.rfind('\n', start);
            if (end == text.npos || !end || text.substr(end + 1, start - end - 1).find_first_not_of(" \t") != text.npos) { return {}; }
            const auto begin = text.rfind('\n', end - 1) + 1;
            const auto line = text.substr(begin, end - begin);
            const auto first = line.find_first_not_of(" \t");
            if (first == line.npos || line.substr(first, 2) != "//") { return {}; }
            const auto tag = line.find_first_not_of(" \t", first + 2);
            if (tag == line.npos) { return {}; }
            for (const std::string_view key : {"@vertexAttribute", "@primitiveData", "@instanceData"})
            {
                if (line.substr(tag, key.size()) == key) { return line; }
            }
            return {};
        }

        // Specialize the entry prologue once for both reflection and bindless compilation.
        // Authored passes keep their outputs and any additional pass-specific clipping.
        bool PrepareSurfaceEntries(std::string& code, const ShaderLayout& layout, std::string& error)
        {
            const auto& inputs = layout.inputs;
            const bool hasData = std::any_of(inputs.fields.begin(), inputs.fields.end(),
                [](const MeshInput& field) { return field.kind != MeshInputKind::VertexAttribute; });
            if (!hasData && !layout.hasCoverage) { return true; }
            if (layout.hasCoverage)
            {
                if (!layout.hasDepthNormalsEntry)
                { code += "\nfloat4 DepthNormalsPSMain(VertexOutput v) : SV_Target0 { return DefaultDepthNormals(v); }\n"; }
                if (!layout.hasShadowDepthEntry)
                { code += "\nvoid ShadowDepthPSMain(VertexOutput v) {}\n"; }
            }
            const auto tokens = Tokenize(code);
            std::string result;
            size_t copied = 0;
            for (TokenCursor cursor{tokens}; !cursor.Peek().empty(); ++cursor.index)
            {
                const auto name = cursor.Peek();
                if ((name != "PSMain" && name != "GBufferPSMain" && name != "DepthNormalsPSMain" &&
                     name != "ShadowDepthPSMain" && name != "CustomDepthPSMain") ||
                    !EntryDefinition(cursor, name)) { continue; }
                std::string_view argument;
                while (cursor.Peek() != "{")
                {
                    if (cursor.Take("VertexOutput")) { argument = cursor.Peek(); }
                    ++cursor.index;
                }
                if (argument.empty()) { error = "surface inputs require a named VertexOutput argument in " + std::string(name); return false; }
                const size_t start = cursor.Peek().data() - code.data() + 1;
                result.append(code, copied, start - copied);
                if (hasData)
                {
                    result += " ByteAddressBuffer MikuMeshData = ResourceDescriptorHeap[draw.meshInputBufferIndex];";
                    result += MeshDataAssignments(inputs, argument, "MikuMeshData");
                }
                // An authored custom depth pass owns its coverage independently.
                if (layout.hasCoverage && name != "CustomDepthPSMain") { result += " clip(GetMaterialCoverage(" + std::string(argument) + "));"; }
                copied = start;
            }
            result.append(code, copied);
            code.swap(result);
            return true;
        }

        // Recognize public top-level declarations. Functions, struct members, locals, and
        // explicitly static globals belong to the author's implementation and are left intact.
        bool Scan(std::string_view text, HlslSource* source, ShaderLayout* layout,
                  std::size_t& errorOffset, std::string& error)
        {
            const std::vector<std::string_view> tokens = Tokenize(text);
            int braces = 0, parentheses = 0, conditionals = 0;
            bool statementStart = true, entry = false;
            std::string reflected;
            std::size_t copied = 0, reflectedStart = 0;
            for (TokenCursor cursor{tokens}; !cursor.Peek().empty(); ++cursor.index)
            {
                const std::string_view token = cursor.Peek();
                if (token.front() == '#')
                {
                    const std::string_view directive = token.substr(1);
                    const std::size_t first = directive.find_first_not_of(" \t");
                    if (first != directive.npos)
                    {
                        const std::string_view name = directive.substr(first, directive.find_first_of(" \t(", first) - first);
                        if (name == "if" || name == "ifdef" || name == "ifndef") { ++conditionals; }
                        else if (name == "endif" && conditionals) { --conditionals; }
                    }
                    continue;
                }
                if (!braces && !parentheses && token == "PSMain" && EntryDefinition(cursor))
                {
                    entry = true;
                    if (!source) { return true; }
                }
                if (source && !braces && !parentheses && token == "GetMaterialCoverage" && EntryDefinition(cursor, token))
                { layout->hasCoverage = true; }
                if (source && !braces && !parentheses && token == "GBufferPSMain" && EntryDefinition(cursor, token))
                { layout->hasGBufferEntry = true; }
                if (source && !braces && !parentheses && token == "DepthNormalsPSMain" && EntryDefinition(cursor, token))
                { layout->hasDepthNormalsEntry = true; }
                if (source && !braces && !parentheses && token == "ShadowDepthPSMain" && EntryDefinition(cursor, token))
                { layout->hasShadowDepthEntry = true; }
                if (source && !braces && !parentheses && token == "CustomDepthPSMain" && EntryDefinition(cursor, token))
                { layout->hasCustomDepthEntry = true; }
                if (source && !braces && !parentheses && token == "ColorGradingPSMain" && EntryDefinition(cursor, token))
                { layout->hasColorGradingEntry = true; }
                if (source && !braces && !parentheses && token == "LocalExposurePSMain" && EntryDefinition(cursor, token))
                { layout->hasLocalExposureEntry = true; }
                if (source && !braces && !parentheses && token == "AmbientOcclusionPSMain" && EntryDefinition(cursor, token))
                { layout->hasAmbientOcclusion = true; }
                if (source && !braces && !parentheses && token == "ScreenFogPSMain" && EntryDefinition(cursor, token))
                { layout->hasScreenFog = true; }
                if (source && !braces && !parentheses && token == "LightWrapSetupPSMain" && EntryDefinition(cursor, token))
                { layout->hasLightWrapSetup = true; }
                if (source && !braces && !parentheses && token == "LightWrapCompositePSMain" && EntryDefinition(cursor, token))
                { layout->hasLightWrapComposite = true; }
                if (token == "{") { ++braces; }
                else if (token == "}") { --braces; statementStart = braces == 0; continue; }
                else if (token == "(") { ++parentheses; }
                else if (token == ")") { --parentheses; }
                if (braces || parentheses) { continue; }
                if (token == ";") { statementStart = true; continue; }
                const bool candidate = statementStart && source && !conditionals;
                statementStart = false;
                if (!candidate) { continue; }

                TokenCursor declaration = cursor;
                declaration.Take("uniform");
                const std::optional<ShaderParameterType> type = ParseShaderParameterType(declaration.Peek());
                errorOffset = static_cast<std::size_t>(token.data() - text.data());
                const auto inputLine = InputHintBefore(text, errorOffset);
                if (!type)
                {
                    if (!inputLine.empty()) { error = "expected a float, float2, float3 or float4 mesh input"; return false; }
                    continue;
                }
                ++declaration.index;
                if (IsShaderTextureParameter(*type) && declaration.Take("<") &&
                    (!declaration.Take("float4") || !declaration.Take(">")))
                { error = "mesh texture parameters use Texture2D or Texture2D<float4>"; return false; }
                ShaderParameter parameter;
                parameter.name = std::string(declaration.Peek());
                if (!IsShaderParameterName(parameter.name)) { continue; }
                ++declaration.index;
                if (declaration.Peek() == "(")
                {
                    if (!inputLine.empty()) { error = "expected a mesh input declaration before function " + parameter.name; return false; }
                    continue;
                }
                if (layout->Find(parameter.name) || layout->inputs.Find(parameter.name)) { error = "duplicate mesh shader parameter: " + parameter.name; return false; }
                parameter.defaultValue.type = *type;
                if (IsShaderResourceParameter(*type)) { parameter.defaultValue.resourceKey = DefaultShaderResource(*type); }
                if (declaration.Take("=") && !ReadDefault(declaration, parameter.defaultValue))
                { error = "expected a numeric literal or a vector constructor for " + parameter.name; return false; }
                const std::string_view semicolon = declaration.Peek();
                if (semicolon != ";") { error = "expected a single mesh parameter declaration ending in ';': " + parameter.name; return false; }
                const std::size_t end = static_cast<std::size_t>(semicolon.data() - text.data()) + 1;
                MeshInputHint input;
                if (!ReadHints(inputLine, parameter, error, &input) ||
                    !ReadHints(text.substr(end), parameter, error, &input)) { return false; }
                source->bindless.append(text.substr(copied, errorOffset - copied));
                if (input.kind)
                {
                    if (source->target != ShaderTarget::Surface || IsShaderResourceParameter(*type))
                    { error = "mesh inputs require Surface float, float2, float3 or float4"; return false; }
                    for (const auto name : {"position", "normal", "uv", "worldPosition", "viewNormal", "uv1", "tangent", "color", "instanceID"})
                    {
                        if (parameter.name == name) { error = "reserved VertexOutput member: " + parameter.name; return false; }
                    }
                    std::string replacement;
                    if (*input.kind != MeshInputKind::VertexAttribute)
                    { replacement = "static " + std::string(ShaderParameterTypeName(*type)) + " " + parameter.name + ";"; }
                    source->bindless += replacement;
                    reflected.append(text.substr(reflectedStart, errorOffset - reflectedStart));
                    reflected += replacement;
                    reflected.append(std::count(text.begin() + errorOffset, text.begin() + end, '\n'), '\n');
                    reflectedStart = end;
                    layout->inputs.Append(*input.kind, std::move(parameter), std::move(input.attribute), input.positionFromOffset);
                }
                else
                {
                    if (!layout->Append(std::move(parameter))) { error = "shader parameter layout is too large"; return false; }
                    source->bindless += BoundDeclaration(layout->parameters.back());
                }
                // Keep DXC diagnostics on the original source lines for multiline declarations.
                source->bindless.append(std::count(text.begin() + errorOffset, text.begin() + end, '\n'), '\n');
                copied = end;
                cursor.index = declaration.index;
                statementStart = true;
            }
            if (source)
            {
                source->bindless.append(text.substr(copied));
                if (reflectedStart)
                {
                    reflected.append(text.substr(reflectedStart));
                    source->authored.swap(reflected);
                }
                if (!PrepareSurfaceEntries(source->authored, *layout, error) ||
                    !PrepareSurfaceEntries(source->bindless, *layout, error)) { return false; }
            }
            if (!entry) { error = "expected a pixel shader function named PSMain"; }
            return entry;
        }
    }

    std::string MeshDataAssignments(const MeshInputLayout& inputs, std::string_view argument, std::string_view buffer)
    {
        std::string result;
        for (const auto& input : inputs.fields)
        {
            if (input.kind == MeshInputKind::VertexAttribute) { continue; }
            const auto& field = input.field;
            const auto width = ShaderParameterComponents(field.defaultValue.type);
            const bool instance = input.kind == MeshInputKind::InstanceData;
            result += " " + field.name + " = asfloat(" + std::string(buffer) + ".Load";
            if (width > 1) { result += std::to_string(width); }
            result += "(draw.meshInputOffset + " + std::to_string(field.byteOffset + (instance ? inputs.headerBytes : 0)) + "u";
            if (instance) { result += " + " + std::string(argument) + ".instanceID * " + std::to_string(inputs.instanceStride) + "u"; }
            result += "));";
        }
        return result;
    }

    // One HLSL structured buffer element. Project fields live only in the shared include.
    bool LoadLightParameterLayout(const std::filesystem::path& file, ShaderParameterLayout& layout, std::string* error)
    {
        std::string text, diagnostic;
        if (!ReadSource(file, text)) { return Log::Error("Cannot read " + file.u8string(), error); }
        const auto tokens = Tokenize(text);
        TokenCursor cursor{tokens};
        ShaderParameterLayout parsed;
        const auto invalid = [&] { return Log::Error("Invalid LightParameters declaration in " + file.u8string() +
            " near " + std::string(cursor.Peek()) + " " + diagnostic, error); };
        const bool guard = cursor.Peek().substr(0, 7) == "#ifndef";
        if (guard)
        {
            ++cursor.index;
            if (cursor.Peek().substr(0, 7) != "#define") { return invalid(); }
            ++cursor.index;
        }
        if (!cursor.Take("struct") || !cursor.Take("LightParameters") || !cursor.Take("{")) { return invalid(); }
        while (!cursor.Take("}"))
        {
            ShaderParameter field;
            field.unsignedInteger = cursor.Take("uint");
            if (!field.unsignedInteger && !cursor.Take("float")) { return invalid(); }
            field.name = cursor.Peek();
            if (!IsShaderParameterName(field.name) || parsed.Find(field.name)) { return invalid(); }
            ++cursor.index;
            const auto end = cursor.Peek();
            if (!cursor.Take(";") || !ReadHints(std::string_view(text).substr(end.data() - text.data() + 1), field, diagnostic) ||
                !parsed.Append(std::move(field))) { return invalid(); }
        }
        if (!cursor.Take(";") || !parsed.byteSize || parsed.byteSize > 2048) { return invalid(); }
        if (guard && cursor.Peek().substr(0, 6) == "#endif") { ++cursor.index; }
        if (!cursor.Peek().empty()) { return invalid(); }
        layout = std::move(parsed);
        return true;
    }

    // Only leading line comments can supply metadata. Ignore strings, function bodies and includes.
    static bool ReadHeader(std::string_view text, ShaderTarget& result, std::size_t& offset, std::string& error, std::string* extension = nullptr, ShaderLayout* layout = nullptr)
    {
        std::string_view domain, pass, gBuffer, lightParameters, grading, blend, twoSided, localExposure, surfaceMask, alignLightWrapMask, convolution, vertexModifier;
        for (std::size_t i = 0; i < text.size();)
        {
            const auto first = text.find_first_not_of(" \r\t\n", i);
            if (first == text.npos) { break; }
            if (text.substr(first, 2) == "/*")
            {
                const auto end = text.find("*/", first + 2);
                if (end == text.npos) { break; }
                i = end + 2;
                continue;
            }
            if (text.substr(first, 2) != "//") { break; }
            const auto end = text.find('\n', first);
            auto line = text.substr(first + 2, end - first - 2);
            i = end == text.npos ? text.size() : end + 1;
            const auto start = line.find_first_not_of(" \t");
            if (start == line.npos) { continue; }
            line.remove_prefix(start);
            const auto split = line.find_first_of(" \t\r");
            const auto key = line.substr(0, split);
            std::string_view* dest = nullptr;
            if (key == "@domain") { dest = &domain; }
            else if (key == "@gbuffer") { dest = &gBuffer; }
            else if (key == "@pass") { dest = &pass; }
            else if (key == "@lightParameters") { dest = &lightParameters; }
            else if (key == "@colorGrading") { dest = &grading; }
            else if (key == "@vertexModifier") { dest = &vertexModifier; }
            else if (key == "@surfaceMask") { dest = &surfaceMask; }
            else if (key == "@alignLightWrapMask") { dest = &alignLightWrapMask; }
            else if (key == "@localExposure") { dest = &localExposure; }
            else if (key == "@convolutionBloom") { dest = &convolution; }
            else if (key == "@blend") { dest = &blend; }
            else if (key == "@twoSided") { dest = &twoSided; }
            else { continue; }
            offset = first;
            const auto value = line.find_first_not_of(" \t\r", split);
            if (!dest->empty() || value == line.npos)
            { error = "duplicate or empty " + std::string(key); return false; }
            *dest = line.substr(value, line.find_last_not_of(" \t\r") - value + 1);
        }
        if ((domain.empty() || domain == "Surface") &&
            (pass.empty() || pass == "SingleLayerWater" || pass == "CartoonOutline")) { result = ShaderTarget::Surface; }
        else if (domain == "PostProcess" && pass.empty()) { result = ShaderTarget::PostProcess; }
        else if (domain == "ScreenPass" && pass == "SceneLighting") { result = ShaderTarget::SceneLighting; }
        else if (domain == "ScreenPass" && pass == "ShadingMask") { result = ShaderTarget::ShadingMask; }
        else { error = "invalid domain or pass (Surface: CartoonOutline/SingleLayerWater, ScreenPass: SceneLighting/ShadingMask, PostProcess: no pass)"; return false; }
        if (!gBuffer.empty() && (result != ShaderTarget::Surface || gBuffer != "Layer"))
        { error = "@gbuffer Layer requires a Surface shader"; return false; }
        if (!grading.empty() && (result != ShaderTarget::PostProcess || grading != "static"))
        { error = "@colorGrading static requires a PostProcess shader"; return false; }
        if (!vertexModifier.empty() && (result != ShaderTarget::Surface || vertexModifier != "ModifySurfaceVertex"))
        { error = "@vertexModifier expects ModifySurfaceVertex on a Surface shader"; return false; }
        if (!surfaceMask.empty() && (result != ShaderTarget::ShadingMask || (surfaceMask != "true" && surfaceMask != "false")))
        { error = "@surfaceMask expects true or false on a ShadingMask shader"; return false; }
        if (!alignLightWrapMask.empty() && (result != ShaderTarget::PostProcess ||
            (alignLightWrapMask != "true" && alignLightWrapMask != "false" && alignLightWrapMask != "pixelOffsets")))
        { error = "@alignLightWrapMask expects true, false or pixelOffsets on a PostProcess shader"; return false; }
        if (!localExposure.empty() && (result != ShaderTarget::PostProcess || (localExposure != "true" && localExposure != "false")))
        { error = "@localExposure expects true or false on a PostProcess shader"; return false; }
        if (result != ShaderTarget::Surface && (!blend.empty() || !twoSided.empty()))
        { error = "@blend and @twoSided require a Surface shader"; return false; }
        std::optional<SurfaceBlendMode> mode;
        if (blend == "Opaque") { mode = SurfaceBlendMode::Opaque; }
        else if (blend == "Masked") { mode = SurfaceBlendMode::Mask; }
        else if (blend == "Translucent") { mode = SurfaceBlendMode::Blend; }
        else if (!blend.empty()) { error = "@blend expects Opaque, Masked or Translucent"; return false; }
        if (!twoSided.empty() && twoSided != "true" && twoSided != "false")
        { error = "@twoSided expects true or false"; return false; }
        if (layout)
        {
            layout->surfacePass = pass == "SingleLayerWater" ? SurfacePass::SingleLayerWater :
                                  pass == "CartoonOutline" ? SurfacePass::CartoonOutline : SurfacePass::Default;
            layout->staticColorGrading = grading == "static";
            layout->vertexModifier = !vertexModifier.empty();
            layout->gBufferRequiresLayer = gBuffer == "Layer";
            layout->readsSurfaceMask = surfaceMask == "true";
            layout->lightWrapMask = alignLightWrapMask == "pixelOffsets" ? LightWrapMaskMode::PixelOffsets :
                                    alignLightWrapMask == "true" ? LightWrapMaskMode::Aligned : LightWrapMaskMode::Native;
            layout->localExposure = localExposure == "true";
            layout->convolutionBloom = std::string(convolution);
            layout->blendMode = mode;
            if (!twoSided.empty()) { layout->twoSided = twoSided == "true"; }
        }
        if (!lightParameters.empty())
        {
            if (result != ShaderTarget::SceneLighting || !IsNormalizedRelativePath(lightParameters) ||
                std::filesystem::u8path(lightParameters).extension() != ".hlsli")
            { error = "@lightParameters requires a SceneLighting shader and a Content-relative .hlsli file"; return false; }
            if (extension) { *extension = lightParameters; }
        }
        return true;
    }

    std::optional<ShaderTarget> ReadShaderTarget(const std::filesystem::path& file)
    {
        std::string code, diagnostic;
        std::size_t offset = 0;
        ShaderTarget target{};
        if (!ReadSource(file, code) || !ReadHeader(code, target, offset, diagnostic) ||
            !Scan(code, nullptr, nullptr, offset, diagnostic)) { return std::nullopt; }
        return target;
    }

    bool LoadHlslSource(const std::filesystem::path& file, const std::filesystem::path& includeRoot,
                        HlslSource& source, ShaderLayout& layout, std::string* error)
    {
        if (!ReadSource(file, source.authored)) { return Log::Error("Cannot read HLSL source: " + file.u8string(), error); }
        if (!ExpandParameterFiles(file, includeRoot, source, error)) { return false; }
        std::string diagnostic;
        std::size_t offset = 0;
        if (ReadHeader(source.authored, source.target, offset, diagnostic, &source.lightParameterFile, &layout) &&
            Scan(source.authored, &source, &layout, offset, diagnostic))
        {
            if (layout.hasGBufferEntry && source.target != ShaderTarget::Surface)
            { diagnostic = "GBufferPSMain requires a Surface shader"; }
            else if (layout.gBufferRequiresLayer && !layout.hasGBufferEntry)
            { diagnostic = "@gbuffer Layer requires GBufferPSMain"; }
            else if ((layout.hasCoverage || layout.hasDepthNormalsEntry || layout.hasShadowDepthEntry || layout.hasCustomDepthEntry) && DomainOf(source.target) != ShaderDomain::Surface)
            { diagnostic = "coverage, depth and shadow entries require a Surface shader"; }
            else if (layout.hasAmbientOcclusion && source.target != ShaderTarget::ShadingMask)
            { diagnostic = "AmbientOcclusionPSMain requires a ShadingMask shader"; }
            else if (layout.hasScreenFog && source.target != ShaderTarget::PostProcess)
            { diagnostic = "ScreenFogPSMain requires a PostProcess shader"; }
            else if (layout.hasLightWrapSetup != layout.hasLightWrapComposite ||
                     (layout.hasLightWrapSetup && source.target != ShaderTarget::PostProcess))
            { diagnostic = "LightWrapSetupPSMain and LightWrapCompositePSMain must be paired on a PostProcess shader"; }
            else if (layout.lightWrapMask != LightWrapMaskMode::Native && !layout.hasLightWrapSetup)
            { diagnostic = "@alignLightWrapMask requires LightWrapSetupPSMain and LightWrapCompositePSMain"; }
            else if (layout.hasLocalExposureEntry && !layout.localExposure)
            { diagnostic = "LocalExposurePSMain requires @localExposure true on a PostProcess shader"; }
            else if (layout.staticColorGrading && !layout.hasColorGradingEntry)
            { diagnostic = "@colorGrading static requires ColorGradingPSMain"; }
            else if (layout.hasColorGradingEntry && DomainOf(source.target) != ShaderDomain::PostProcess)
            { diagnostic = "ColorGradingPSMain requires a PostProcess shader"; }
            else if (!layout.convolutionBloom.empty() && (source.target != ShaderTarget::PostProcess ||
                     !layout.Find(layout.convolutionBloom) ||
                     layout.Find(layout.convolutionBloom)->defaultValue.type != ShaderParameterType::Texture2D))
            { diagnostic = "@convolutionBloom requires a Texture2D parameter on a PostProcess shader"; }
            else { return true; }
        }
        const std::size_t line = 1 + std::count(source.authored.begin(), source.authored.begin() + offset, '\n');
        return Log::Error(file.u8string() + "(" + std::to_string(line) + "): " + diagnostic, error);
    }
}
