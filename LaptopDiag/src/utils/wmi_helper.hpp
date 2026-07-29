#pragma once

#include <string>
#include <vector>
#include <map>
#include <comdef.h>
#include <Wbemidl.h>

#pragma comment(lib, "wbemuuid.lib")

namespace laptopdiag {

/**
 * @brief RAII wrapper for WMI COM queries.
 */
class WmiQuery {
public:
    WmiQuery(const std::wstring& wmiClass, const std::vector<std::wstring>& properties);
    ~WmiQuery();

    WmiQuery(const WmiQuery&) = delete;
    WmiQuery& operator=(const WmiQuery&) = delete;

    std::vector<std::map<std::wstring, std::wstring>> Execute();

private:
    std::wstring wmiClass_;
    std::vector<std::wstring> properties_;
    bool comInitialized_ = false;
    IWbemLocator* locator_ = nullptr;
    IWbemServices* services_ = nullptr;
};

} // namespace laptopdiag
