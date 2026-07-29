#include "utils/wmi_helper.hpp"
#include "core/logger.hpp"

#include <sstream>

namespace laptopdiag {

WmiQuery::WmiQuery(const std::wstring& wmiClass, const std::vector<std::wstring>& properties)
    : wmiClass_(wmiClass), properties_(properties) {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    comInitialized_ = SUCCEEDED(hr) || hr == RPC_E_CHANGED_MODE;

    if (FAILED(CoInitializeSecurity(nullptr, -1, nullptr, nullptr,
                                    RPC_C_AUTHN_LEVEL_DEFAULT,
                                    RPC_C_IMP_LEVEL_IMPERSONATE,
                                    nullptr, EOAC_NONE, nullptr))) {
        // May already be initialized
    }

    hr = CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
                          IID_IWbemLocator, reinterpret_cast<void**>(&locator_));
    if (FAILED(hr)) {
        LOG_ERROR("Failed to create WbemLocator");
        return;
    }

    hr = locator_->ConnectServer(_bstr_t(L"ROOT\\CIMV2"), nullptr, nullptr, nullptr,
                                 0, nullptr, nullptr, &services_);
    if (FAILED(hr)) {
        LOG_ERROR("Failed to connect to WMI");
        return;
    }

    CoSetProxyBlanket(services_, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
                      RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE,
                      nullptr, EOAC_NONE);
}

WmiQuery::~WmiQuery() {
    if (services_) services_->Release();
    if (locator_) locator_->Release();
    if (comInitialized_) CoUninitialize();
}

std::vector<std::map<std::wstring, std::wstring>> WmiQuery::Execute() {
    std::vector<std::map<std::wstring, std::wstring>> results;
    if (!services_) return results;

    std::wstring query = L"SELECT ";
    for (size_t i = 0; i < properties_.size(); ++i) {
        if (i > 0) query += L",";
        query += properties_[i];
    }
    query += L" FROM " + wmiClass_;

    IEnumWbemClassObject* enumerator = nullptr;
    HRESULT hr = services_->ExecQuery(
        _bstr_t(L"WQL"), _bstr_t(query.c_str()),
        WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
        nullptr, &enumerator);

    if (FAILED(hr) || !enumerator) return results;

    IWbemClassObject* obj = nullptr;
    ULONG returned = 0;

    while (enumerator->Next(WBEM_INFINITE, 1, &obj, &returned) == S_OK && returned > 0) {
        std::map<std::wstring, std::wstring> row;
        for (const auto& prop : properties_) {
            VARIANT vt;
            VariantInit(&vt);
            if (SUCCEEDED(obj->Get(prop.c_str(), 0, &vt, nullptr, nullptr))) {
                if (vt.vt == VT_BSTR && vt.bstrVal) {
                    row[prop] = vt.bstrVal;
                } else if (vt.vt == VT_I4) {
                    row[prop] = std::to_wstring(vt.lVal);
                } else if (vt.vt == VT_UI4) {
                    row[prop] = std::to_wstring(vt.ulVal);
                } else if (vt.vt == VT_UI8) {
                    row[prop] = std::to_wstring(vt.ullVal);
                }
            }
            VariantClear(&vt);
        }
        results.push_back(std::move(row));
        obj->Release();
    }

    enumerator->Release();
    return results;
}

} // namespace laptopdiag
