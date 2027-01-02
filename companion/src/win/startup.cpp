#include "startup.h"

#include <windows.h>

#include <appmodel.h>

#include "winrt.h"

// De windows.applicationmodel.h (voir winrt.h).
namespace abi {

enum class TaskState : int { Disabled, DisabledByUser, Enabled, DisabledByPolicy, EnabledByPolicy };

struct StartupTask : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE RequestEnableAsync(winrt::Later<TaskState>** operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE Disable() = 0;
    virtual HRESULT STDMETHODCALLTYPE get_State(TaskState* value) = 0;
    virtual HRESULT STDMETHODCALLTYPE get_TaskId(HSTRING* value) = 0;
};
struct StartupTaskStatics : IInspectable {
    virtual HRESULT STDMETHODCALLTYPE GetForCurrentPackageAsync(IUnknown** operation) = 0;
    virtual HRESULT STDMETHODCALLTYPE GetAsync(HSTRING taskId, winrt::Later<StartupTask*>** operation) = 0;
};

}  // namespace abi

namespace {

using namespace abi;

constexpr wchar_t kClass[] = L"Windows.ApplicationModel.StartupTask";
constexpr wchar_t kTaskId[] = L"GribouilleReveil";  // le même que dans store/AppxManifest.xml
constexpr DWORD kPatienceMs = 3000;

constexpr IID kStaticsId{0xee5b60bd, 0xa148, 0x41a7, {0xb2, 0x6e, 0xe8, 0xb8, 0x8a, 0x1e, 0x62, 0xf8}};

bool open(Com<StartupTask>& task) {
    const winrt::Text name(kClass), id(kTaskId);
    Com<StartupTaskStatics> statics;
    Com<winrt::Later<StartupTask*>> operation;
    return SUCCEEDED(RoGetActivationFactory(name.value, kStaticsId, reinterpret_cast<void**>(&statics))) &&
           SUCCEEDED(statics->GetAsync(id.value, &operation)) && winrt::wait(operation.p, task.p, kPatienceMs) && task.p;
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
    Com<winrt::Later<TaskState>> operation;
    TaskState state{};
    return open(task) && SUCCEEDED(task->RequestEnableAsync(&operation)) && winrt::wait(operation.p, state, kPatienceMs) && isOn(state);
}

void disable() {
    Com<StartupTask> task;
    if (open(task)) task->Disable();
}

}  // namespace startup
