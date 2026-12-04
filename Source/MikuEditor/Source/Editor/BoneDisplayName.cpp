#include "BoneDisplayName.h"

#include <unordered_map>

namespace MIKU
{
    namespace
    {
        using NameTable = std::unordered_map<std::string_view, std::string_view>;

        // Match whole bone terms before interpreting rig suffixes. In MMD, 腕 is
        // the upper arm, 手首 the wrist, and 手捩 the forearm twist joint.
        const NameTable BoneTerms = {
            {"全ての親", "总根骨"}, {"全親", "总根骨"}, {"センター", "中心"}, {"グルーブ", "律动"},
            {"操作中心", "操作中心"}, {"上半身", "上半身"}, {"下半身", "下半身"}, {"腰", "腰部"},
            {"腰キャンセル右", "右腰部补偿"}, {"腰キャンセル左", "左腰部补偿"},
            {"首", "颈部"}, {"頭", "头部"}, {"目", "眼睛"}, {"両目", "双眼"},
            {"まぶた", "眼睑"}, {"眉", "眉毛"}, {"あご", "下颌"}, {"顎", "下颌"},
            {"歯上", "上排牙齿"}, {"歯下", "下排牙齿"}, {"舌", "舌头"},
            {"肩", "肩"}, {"鎖骨", "锁骨"}, {"腕", "上臂"}, {"腕捩", "上臂扭转"},
            {"ひじ", "肘"}, {"肘", "肘"}, {"手捩", "前臂扭转"}, {"手首", "手腕"}, {"手", "手"},
            {"親指", "拇指"}, {"人指", "食指"}, {"人差指", "食指"}, {"人差し指", "食指"},
            {"中指", "中指"}, {"薬指", "无名指"}, {"小指", "小指"},
            {"足", "大腿"}, {"ひざ", "膝"}, {"膝", "膝"}, {"足首", "脚踝"},
            {"足ＩＫ", "足部IK"}, {"足IK", "足部IK"}, {"足先", "脚尖"}, {"つま先", "脚趾"},
            {"ダミー", "辅助骨"}, {"スカート", "裙摆"}, {"リボン", "丝带"},
            {"手リボン", "手部丝带"}, {"足リボン", "脚部丝带"}, {"手飾り", "手饰"}, {"首飾り", "颈饰"},
            {"髪", "头发"}, {"髮", "头发"}, {"前髪", "刘海"}, {"前髮", "刘海"},
            {"後髪", "后发"}, {"後ろ髪", "后发"}, {"横髪", "侧发"}, {"アホ毛", "呆毛"},
            {"ブロック", "分块"}, {"中ブロック", "中间分块"}, {"花", "花饰"}, {"鳥", "鸟饰"},
        };

        bool TranslateSuffix(std::string_view source, std::string& result)
        {
            struct Ending { std::string_view source, label; };
            constexpr Ending endings[] = {{"補助", "辅助"}, {"親", "根"}, {"先", "末端"}};
            std::string_view endingLabel;
            for (const Ending& ending : endings)
            {
                if (source.size() >= ending.source.size() && source.substr(source.size() - ending.source.size()) == ending.source)
                {
                    source.remove_suffix(ending.source.size());
                    endingLabel = ending.label;
                    break;
                }
            }

            // Designers use tags such as WIK, D and A1 for variants in a chain.
            constexpr Ending tags[] = {{"ＩＫ", "IK"}, {"WIK", "WIK"}, {"IK", "IK"}, {"EX", "EX"},
                {"W", "W"}, {"P", "P"}, {"A", "A"}, {"B", "B"}, {"C", "C"}, {"D", "D"}};
            for (const Ending& tag : tags)
            {
                if (source.substr(0, tag.source.size()) == tag.source)
                {
                    result += tag.label;
                    source.remove_prefix(tag.source.size());
                    break;
                }
            }

            constexpr std::string_view wideDigits[] = {"０", "１", "２", "３", "４", "５", "６", "７", "８", "９"};
            while (!source.empty())
            {
                const char first = source.front();
                if ((first >= '0' && first <= '9') || first == '_' || first == '.' || first == '-')
                {
                    result += first;
                    source.remove_prefix(1);
                    continue;
                }
                std::size_t digit = 0;
                while (digit < 10 && source.substr(0, wideDigits[digit].size()) != wideDigits[digit]) { ++digit; }
                if (digit == 10) { return false; }
                result += static_cast<char>('0' + digit);
                source.remove_prefix(wideDigits[digit].size());
            }
            result += endingLabel;
            return true;
        }
    }

    std::string GetBoneDisplayName(std::string_view sourceName)
    {
        std::string_view term = sourceName;
        std::string_view side;
        if (term.substr(0, std::string_view("左").size()) == "左" || term.substr(0, std::string_view("右").size()) == "右")
        {
            side = term.substr(0, std::string_view("左").size());
            term.remove_prefix(side.size());
        }

        // Try the longest stem first so that つま先 and 足先 are anatomical names
        // in their own right, even though 先 can also be an end-of-chain suffix.
        for (std::size_t length = term.size(); length > 0; --length)
        {
            const NameTable::const_iterator match = BoneTerms.find(term.substr(0, length));
            if (match == BoneTerms.end()) { continue; }
            std::string label(side);
            label += match->second;
            if (TranslateSuffix(term.substr(length), label)) { return label; }
            break;
        }
        return std::string(sourceName);
    }
}
