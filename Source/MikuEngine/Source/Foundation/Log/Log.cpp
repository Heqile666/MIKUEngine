#include "mikupch.h"
#include "Foundation/Log/Log.h"
#include "spdlog/sinks/stdout_color_sinks.h"

namespace MIKU
{
    const std::shared_ptr<spdlog::sinks::ringbuffer_sink_mt>& Log::GetHistory()
    {
        static const std::shared_ptr<spdlog::sinks::ringbuffer_sink_mt> history = std::make_shared<spdlog::sinks::ringbuffer_sink_mt>(1024);
        return history;
    }

    static std::shared_ptr<spdlog::logger> CreateLogger(const char* name)
    {
        std::shared_ptr<spdlog::logger> logger = spdlog::stdout_color_mt(name);
        logger->sinks().push_back(Log::GetHistory());
        logger->set_pattern("%^[%T] %n; %v%$");
        logger->set_level(spdlog::level::trace);
        return logger;
    }

    const std::shared_ptr<spdlog::logger>& Log::GetCoreLogger()
    {
        static const std::shared_ptr<spdlog::logger> logger = CreateLogger("MIKUEngine");
        return logger;
    }

    const std::shared_ptr<spdlog::logger>& Log::GetClientLogger()
    {
        static const std::shared_ptr<spdlog::logger> logger = CreateLogger("APP");
        return logger;
    }

    void Log::Init()
    {
        GetCoreLogger();
        GetClientLogger();
    }

    bool Log::Error(std::string message, std::string* diagnostic)
    {
        MIKU_CORE_ERROR("{}", message);
        if (diagnostic) { *diagnostic = std::move(message); }
        return false;
    }
}
