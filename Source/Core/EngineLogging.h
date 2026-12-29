#pragma once

#include <Core/BuildConfig.h>
#include <Windows.h>

namespace DX12GameEngine
{
    /// 기존 Bin/<구성>/실행파일 기준의 Logs 경로와 빌드별 기본값을 제공한다.
    inline LoggerDesc MakeEngineLoggerDesc()
    {
        LoggerDesc desc;
        desc.minLevel = BUILD_DEFAULT(MinLogLevel);
        desc.logToConsole = BUILD_DEFAULT(LogToConsole);
        desc.logToFile = BUILD_DEFAULT(LogToFile);
        wchar_t path[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
        if (length && length < MAX_PATH)
        {
            desc.logDirectory = std::filesystem::path(path).parent_path()
                .parent_path().parent_path() / L"Logs";
        }
        return desc;
    }
}
