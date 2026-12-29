#include <Windows.h>
#include <Utils/Logger.h>
#ifdef TEST_ENGINE_POLICY
#include <Core/EngineLogging.h>
#endif
#include <iostream>
#include <sstream>

using namespace DX12GameEngine;
namespace fs = std::filesystem;

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    if (GetConsoleWindow()) return 1;
    const auto root = fs::current_path() / std::to_wstring(GetCurrentProcessId());
    if (!fs::create_directory(root)) return 2;
    auto& logger = Logger::Get();
    LoggerDesc desc;
    bool console = false;
#ifdef TEST_ENGINE_POLICY
    desc = MakeEngineLoggerDesc();
#ifdef _DEBUG
    console = true;
#endif
    if (desc.logDirectory != fs::current_path() / "Logs" ||
        desc.filePrefix != L"Engine" || !desc.logToFile ||
        desc.minLevel != (console ? LogLevel::Trace : LogLevel::Warning)) return 3;
#else
    desc.logDirectory = root / "disabled";
    logger.Initialize(desc);
    if (GetConsoleWindow()) return 4;
    logger.Log(LogLevel::Warning, LogCategory::Core, L"default");
    if (GetConsoleWindow() || !fs::is_empty(root)) return 5;
    logger.Shutdown();
    desc.logToFile = true;
    desc.filePrefix = L"External";
#endif
    desc.logDirectory = root / "enabled";
    logger.Initialize(desc);
    if ((GetConsoleWindow() != nullptr) != console) return 6;
    std::wostringstream capture;
    auto* stream = std::wcout.rdbuf(capture.rdbuf());
    logger.Log(LogLevel::Trace, LogCategory::Core, L"trace-marker");
    logger.Log(LogLevel::Warning, LogCategory::Core, L"warning-marker");
    std::wcout.rdbuf(stream);
    logger.Shutdown();
    if (GetConsoleWindow() || (capture.str().find(L"warning-marker") != std::wstring::npos) != console)
        return 7;
    logger.Initialize({});
    logger.Log(LogLevel::Warning, LogCategory::Core, L"after-reset");
    logger.Shutdown();
    if (GetConsoleWindow() || !fs::exists(desc.logDirectory)) return 8;
    int files = 0;
    for (const auto& entry : fs::directory_iterator(desc.logDirectory))
    {
        if (!entry.path().filename().wstring().starts_with(desc.filePrefix + L"_")) return 9;
        std::ifstream file(entry.path());
        std::string text((std::istreambuf_iterator<char>(file)), {});
        if (text.find("warning-marker") == std::string::npos ||
            (text.find("trace-marker") != std::string::npos) != console ||
            text.find("after-reset") != std::string::npos) return 10;
        ++files;
    }
    return files == 1 ? 0 : 11;
}
