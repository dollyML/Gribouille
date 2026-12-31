#include "startup.h"

#include <windows.h>

#include <initguid.h>

#include <appmodel.h>
#include <asyncinfo.h>
#include <inspectable.h>
#include <roapi.h>
#include <winstring.h>

#include "com.h"

// mingw ne fournit pas windows.applicationmodel.h : voici les trois interfaces utiles,
// recopiées du SDK de Windows (l'ordre des fonctions compte). Elles ne sont pas dans l'espace anonyme :
// ne leur voyant aucune implémentation, le compilateur y remplacerait les appels par une erreur.
namespace abi {

enum class TaskState : int { Disabled, DisabledByUser, Enabled, DisabledByPolicy, EnabledByPolicy };

template <typename T>
struct AsyncOperation : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE put_Completed(IUnknown* handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_Completed(IUnknown** handler) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetResults(T* result) = 0;
};
struct StartupTask : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE RequestEnableAsync(AsyncOperation<TaskState>** operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE Disable() = 0;
    virtual HRESULT STDMETHODCALLTYPE get_State(TaskState* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_TaskId(HSTRING* value) = 0;
};
struct StartupTaskStatics : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE GetForCurrentPackageAsync(IUnknown** operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAsync(HSTRING taskId, AsyncOperation<StartupTask*>** operation) = 0;
};

}  // namespace abi

namespace {

using namespace abi;

constexpr wchar_t kClass[] = L"Windows.ApplicationModel.StartupTask";
constexpr wchar_t kTaskId[] = L"GribouilleReveil";  // le même que dans store/AppxManifest.xml
constexpr DWORD kPatienceMs = 3000;

constexpr IID kStaticsId{0xee5b60bd, 0xa148, 0x41a7, {0xb2, 0x6e, 0xe8, 0xb8, 0x8a, 0x1e, 0x62, 0xf8}};

struct Text {
    HSTRING value = nullptr;
    explicit Text(const wchar_t* text) { WindowsCreateString(text, UINT32(lstrlenW(text)), &value); }
    ~Text() { WindowsDeleteString(value); }
};

template <typename T>
bool wait(AsyncOperation<T>* operation, T& result) {
    Com<IAsyncInfo> info;
    if (FAILED(operation->QueryInterface(IID_IAsyncInfo, reinterpret_cast<void**>(&info)))) return false;
    AsyncStatus status = Started;
    for (const DWORD start = GetTickCount(); GetTickCount() - start < kPatienceMs; Sleep(5))
        if (FAILED(info->get_Status(&status)) || status != Started) break;
    return status == Completed && SUCCEEDED(operation->GetResults(&result));
}

bool open(Com<StartupTask>& task) {
    const Text name(kClass), id(kTaskId);
    Com<StartupTaskStatics> statics;
    Com<AsyncOperation<StartupTask*>> operation;
    return SUCCEEDED(RoGetActivationFactory(name.value, kStaticsId, reinterpret_cast<void**>(&statics))) &&
           SUCCEEDED(statics->GetAsync(id.value, &operation)) && wait(operation.p, task.p) && task.p;
}

bool isOn(TaskState state) { return state == TaskState::Enabled || state == TaskState::EnabledByPolicy; }

}  // namespace

namespace startup {

bool packaged() {
    static const bool answer = [] {
        UINT32 length = 0;
        return GetCurrentPackageFullName(&length, nullptr) == ERROR_INSUFFICIENT_BUFFER;
    }();
    return answer;
}

bool enabled() {
    Com<StartupTask> task;
    TaskState state{};
    return open(task) && SUCCEEDED(task->get_State(&state)) && isOn(state);
}

bool enable() {
    Com<StartupTask> task;
    Com<AsyncOperation<TaskState>> operation;
    TaskState state{};
    return open(task) && SUCCEEDED(task->RequestEnableAsync(&operation)) && wait(operation.p, state) && isOn(state);
}

void disable() {
    Com<StartupTask> task;
    if (open(task)) task->Disable();
}

}  // namespace startup
