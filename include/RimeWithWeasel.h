#pragma once
#include <WeaselIPC.h>
#include <WeaselUI.h>
#include <map>
#include <string>
#include <mutex>

#include <DynamicCandidateLayout.h>
#include <DynamicCandidateSelectKeys.h>
#include <rime_api.h>
#include <CloudCandidate.h>
#include <CursorJumpConfig.h>

struct CaseInsensitiveCompare {
  bool operator()(const std::string& str1, const std::string& str2) const {
    std::string str1Lower, str2Lower;
    std::transform(str1.begin(), str1.end(), std::back_inserter(str1Lower),
                   [](char c) { return std::tolower(c); });
    std::transform(str2.begin(), str2.end(), std::back_inserter(str2Lower),
                   [](char c) { return std::tolower(c); });
    return str1Lower < str2Lower;
  }
};

typedef std::map<std::string, bool> AppOptions;
typedef std::map<std::string, AppOptions, CaseInsensitiveCompare>
    AppOptionsByAppName;
typedef std::map<std::string, std::string, CaseInsensitiveCompare>
    ReeditMethodsByAppName;

using CursorJumpOptionsByAppName =
    std::map<std::string, weasel::CursorJumpOverrides, CaseInsensitiveCompare>;

struct SessionStatus {
  SessionStatus()
      : style(weasel::UIStyle()),
        configured_layout_type(weasel::UIStyle::LAYOUT_VERTICAL),
        fullscreen(false),
        __synced(false),
        session_id(0) {
    RIME_STRUCT(RimeStatus, status);
  }
  weasel::UIStyle style;
  weasel::CursorJumpConfig cursor_jump_config;
  weasel::UIStyle::LayoutType configured_layout_type;
  bool fullscreen;
  weasel::DynamicLayoutConfig dynamic_layout_config;
  RimeStatus status;
  bool __synced;
  RimeSessionId session_id;
};
typedef std::map<DWORD, SessionStatus> SessionStatusMap;
typedef DWORD WeaselSessionId;
class RimeWithWeaselHandler : public weasel::RequestHandler {
 public:
  RimeWithWeaselHandler(weasel::UI* ui);
  virtual ~RimeWithWeaselHandler();
  virtual void Initialize();
  virtual void Finalize();
  virtual DWORD FindSession(WeaselSessionId ipc_id);
  virtual DWORD AddSession(LPWSTR buffer, EatLine eat = 0);
  virtual DWORD RemoveSession(WeaselSessionId ipc_id);
  virtual BOOL ProcessKeyEvent(weasel::KeyEvent keyEvent,
                               WeaselSessionId ipc_id,
                               EatLine eat);
  virtual void CommitComposition(WeaselSessionId ipc_id);
  virtual void ClearComposition(WeaselSessionId ipc_id);
  virtual void SelectCandidateOnCurrentPage(size_t index,
                                            WeaselSessionId ipc_id);
  virtual bool HighlightCandidateOnCurrentPage(size_t index,
                                               WeaselSessionId ipc_id,
                                               EatLine eat);
  virtual bool ChangePage(bool backward, WeaselSessionId ipc_id, EatLine eat);
  virtual void FocusIn(DWORD param, WeaselSessionId ipc_id);
  virtual void FocusOut(DWORD param, WeaselSessionId ipc_id);
  virtual void UpdateInputPosition(RECT const& rc, WeaselSessionId ipc_id);
  virtual void StartMaintenance();
  virtual void EndMaintenance();
  virtual void SetOption(WeaselSessionId ipc_id,
                         const std::string& opt,
                         bool val);
  virtual void UpdateColorTheme(BOOL darkMode);

  void OnUpdateUI(std::function<void()> const& cb);

 private:
  void _Setup();
  void _CleanupStaleSessions();
  void _ServiceCloud(RimeSessionId session_id);
  std::unique_ptr<cloud::CloudCandidateManager> m_cloud;
  std::map<RimeSessionId, cloud::CloudQueryContext> m_cloud_queries;
  bool _IsDeployerRunning();
  void _UpdateUI(WeaselSessionId ipc_id);
  void _LoadSchemaSpecificSettings(WeaselSessionId ipc_id,
                                   const std::string& schema_id);
  void _LoadAppInlinePreeditSet(WeaselSessionId ipc_id,
                                bool ignore_app_name = false);
  bool _ShowMessage(weasel::Context& ctx, weasel::Status& status);
  bool _Respond(WeaselSessionId ipc_id, EatLine eat);
  void _ReadClientInfo(WeaselSessionId ipc_id, LPWSTR buffer);
  void _GetCandidateInfo(weasel::CandidateInfo& cinfo,
                         RimeContext& ctx,
                         RimeSessionId session_id);
  void _GetStatus(weasel::Status& stat,
                  WeaselSessionId ipc_id,
                  weasel::Context& ctx);
  void _GetContext(weasel::Context& ctx, RimeSessionId session_id);
  void _UpdateShowNotifications(RimeConfig* config, bool initialize = false);
  void _LoadDynamicLayoutConfig(RimeConfig* config,
                                weasel::DynamicLayoutConfig& dlc,
                                weasel::UIStyle::LayoutType configured_type);
  void _ResolveLayoutForSession(SessionStatus& session_status,
                                const weasel::CandidateInfo& cinfo);
  void _RemapCandidateNavigationKey(SessionStatus& session_status,
                                    RimeSessionId session_id,
                                    weasel::KeyEvent& key_event);

  void _UpdateInlinePreeditStatus(WeaselSessionId ipc_id);

  RimeSessionId to_session_id(WeaselSessionId ipc_id) {
    const auto it = m_session_status_map.find(ipc_id);
    return it != m_session_status_map.end() ? it->second.session_id : 0;
  }
  SessionStatus* find_session_status(WeaselSessionId ipc_id) {
    const auto it = m_session_status_map.find(ipc_id);
    return it != m_session_status_map.end() ? &it->second : nullptr;
  }
  SessionStatus& get_session_status(WeaselSessionId ipc_id) {
    return m_session_status_map[ipc_id];
  }
  SessionStatus& new_session_status(WeaselSessionId ipc_id) {
    return m_session_status_map[ipc_id] = SessionStatus();
  }

  AppOptionsByAppName m_app_options;
  ReeditMethodsByAppName m_reedit_methods;
  weasel::UI* m_ui;  // reference
  DWORD m_active_session;
  bool m_disabled;
  std::string m_last_schema_id;
  std::string m_last_app_name;
  weasel::UIStyle m_base_style;
  weasel::DynamicLayoutConfig m_base_dynamic_layout;
  weasel::UIStyle::LayoutType m_base_configured_layout_type;
  bool m_base_fullscreen;
  weasel::CursorJumpConfig m_base_cursor_jump_config;
  CursorJumpOptionsByAppName m_cursor_jump_app_options;
  std::map<std::string, bool> m_show_notifications;
  std::map<std::string, bool> m_show_notifications_base;
  std::function<void()> _UpdateUICallback;

  static void OnNotify(void* context_object,
                       uintptr_t session_id,
                       const char* message_type,
                       const char* message_value);
  static std::string m_message_type;
  static std::string m_message_value;
  static std::string m_message_label;
  static std::string m_option_name;
  static std::mutex m_notifier_mutex;
  SessionStatusMap m_session_status_map;
  bool m_current_dark_mode;
  bool m_global_ascii_mode;
  int m_show_notifications_time;
  DWORD m_pid;
};
