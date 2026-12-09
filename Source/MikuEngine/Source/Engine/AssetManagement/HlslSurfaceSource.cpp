#include "mikupch.h"
#include "HlslSurfaceSource.h"
#include "ShaderAsset.h"
#include "ShaderParameterJson.h"
#include "Foundation/Log/Log.h"
#include <charconv>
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

        bool ReadHints(std::string_view line, ShaderParameter& parameter, std::string& error)
        {
            line = line.substr(0, line.find_first_of("\r\n"));
            const std::size_t start = line.find_first_not_of(" \t");
            if (start == line.npos || line.substr(start, 2) != "//") { return true; }
            const std::vector<std::string_view> tokens = Tokenize(line.substr(start + 2));
            TokenCursor cursor{tokens};
            while (cursor.Take("@"))
            {
                if (cursor.Take("range"))
                {
                    std::array<float, 2> range{};
                    if (parameter.range || IsShaderResourceParameter(parameter.defaultValue.type) ||
                        !cursor.Take("(") || !cursor.Number(range[0]) || !cursor.Take(",") ||
                        !cursor.Number(range[1]) || !cursor.Take(")") || range[0] >= range[1])
                    { error = "expected @range(min, max) on a numeric parameter"; return false; }
                    parameter.range = range;
                }
                else if (cursor.Take("color"))
                {
                    if (parameter.color || (parameter.defaultValue.type != ShaderParameterType::Float3 &&
                                            parameter.defaultValue.type != ShaderParameterType::Float4))
                    { error = "@color requires a float3 or float4"; return false; }
                    parameter.color = true;
                }
                else if (cursor.Take("label"))
                {
                    if (!cursor.Take("(")) { error = "expected @label(\"display name\")"; return false; }
                    // JSON string escapes also cover UTF-8 display labels and escaped quotes.
                    const std::string_view quoted = cursor.Peek();
                    const nlohmann::json label = nlohmann::json::parse(quoted.begin(), quoted.end(), nullptr, false);
                    ++cursor.index;
                    if (!parameter.displayName.empty() || !label.is_string() || !cursor.Take(")") ||
                        label.get_ref<const std::string&>().empty())
                    { error = "expected a nonempty @label(\"display name\")"; return false; }
                    parameter.displayName = label.get<std::string>();
                }
                else { error = "unknown mesh shader parameter annotation"; return false; }
            }
            return true;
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

        // Recognize public top-level declarations. Functions, struct members, locals, and
        // explicitly static globals belong to the author's implementation and are left intact.
        bool Scan(std::string_view text, HlslSurfaceSource* source, ShaderParameterLayout* layout,
                  std::size_t& errorOffset, std::string& error)
        {
            const std::vector<std::string_view> tokens = Tokenize(text);
            int braces = 0, parentheses = 0, conditionals = 0;
            bool statementStart = true, entry = false;
            std::size_t copied = 0;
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
                if (source && !braces && !parentheses && token == "DepthNormalsPSMain" && EntryDefinition(cursor, token))
                { source->hasDepthNormalsEntry = true; }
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
                if (!type) { continue; }
                ++declaration.index;
                errorOffset = static_cast<std::size_t>(token.data() - text.data());
                if (IsShaderTextureParameter(*type) && declaration.Take("<") &&
                    (!declaration.Take("float4") || !declaration.Take(">")))
                { error = "mesh texture parameters use Texture2D or Texture2D<float4>"; return false; }
                ShaderParameter parameter;
                parameter.name = std::string(declaration.Peek());
                if (!IsShaderParameterName(parameter.name)) { continue; }
                ++declaration.index;
                if (declaration.Peek() == "(") { continue; }
                if (layout->Find(parameter.name)) { error = "duplicate mesh shader parameter: " + parameter.name; return false; }
                parameter.defaultValue.type = *type;
                if (IsShaderResourceParameter(*type)) { parameter.defaultValue.texture = DefaultShaderResource(*type); }
                if (declaration.Take("=") && !ReadDefault(declaration, parameter.defaultValue))
                { error = "expected a numeric literal or a vector constructor for " + parameter.name; return false; }
                const std::string_view semicolon = declaration.Peek();
                if (semicolon != ";") { error = "expected a single mesh parameter declaration ending in ';': " + parameter.name; return false; }
                const std::size_t end = static_cast<std::size_t>(semicolon.data() - text.data()) + 1;
                if (!ReadHints(text.substr(end), parameter, error)) { return false; }
                if (!layout->Append(std::move(parameter))) { error = "shader parameter layout is too large"; return false; }
                source->bindless.append(text.substr(copied, errorOffset - copied));
                source->bindless += BoundDeclaration(layout->parameters.back());
                // Keep DXC diagnostics on the original source lines for multiline declarations.
                source->bindless.append(std::count(text.begin() + errorOffset, text.begin() + end, '\n'), '\n');
                copied = end;
                cursor.index = declaration.index;
                statementStart = true;
            }
            if (source) { source->bindless.append(text.substr(copied)); }
            if (!entry) { error = "expected a mesh pixel shader function named PSMain"; }
            return entry;
        }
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

    bool IsSurfaceShaderSource(const std::filesystem::path& file)
    {
        std::string code, diagnostic;
        std::size_t offset = 0;
        return ReadSource(file, code) && Scan(code, nullptr, nullptr, offset, diagnostic);
    }

    bool LoadHlslSurfaceSource(const std::filesystem::path& file, HlslSurfaceSource& source,
                               ShaderParameterLayout& layout, std::string* error)
    {
        if (!ReadSource(file, source.authored)) { return Log::Error("Cannot read HLSL source: " + file.u8string(), error); }
        std::string diagnostic;
        std::size_t offset = 0;
        if (Scan(source.authored, &source, &layout, offset, diagnostic)) { return true; }
        const std::size_t line = 1 + std::count(source.authored.begin(), source.authored.begin() + offset, '\n');
        return Log::Error(file.u8string() + "(" + std::to_string(line) + "): " + diagnostic, error);
    }
}
