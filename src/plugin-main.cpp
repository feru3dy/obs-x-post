#include <obs-module.h>
#include <obs-frontend-api.h>
#include <plugin-support.h>

#include <QMainWindow>
#include <QMetaObject>
#include <QPointer>

#include "x-post-dock.hpp"

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

static QPointer<XPostDock> dock;

static void on_frontend_event(enum obs_frontend_event event, void *)
{
	if (!dock)
		return;
	if (event == OBS_FRONTEND_EVENT_STREAMING_STARTED) {
		QMetaObject::invokeMethod(dock, [] {
			if (dock)
				dock->onStreamingStarted();
		}, Qt::QueuedConnection);
	} else if (event == OBS_FRONTEND_EVENT_EXIT) {
		dock->saveConfig();
	}
}

bool obs_module_load(void)
{
	auto *main = static_cast<QMainWindow *>(obs_frontend_get_main_window());
	dock = new XPostDock(main);
	if (!obs_frontend_add_dock_by_id("x-post-dock", "X 投稿", dock)) {
		obs_log(LOG_WARNING, "failed to add dock");
		delete dock;
		return false;
	}
	obs_frontend_add_event_callback(on_frontend_event, nullptr);
	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);
	return true;
}

void obs_module_unload(void)
{
	obs_frontend_remove_event_callback(on_frontend_event, nullptr);
	obs_log(LOG_INFO, "plugin unloaded");
}
