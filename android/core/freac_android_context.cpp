#include "freac_android_context.h"

#include <freac.h>
#include <config.h>
#include <utilities.h>
#include <engine/component.h>
#include <jobs/jobmanager.h>
#include <cddb/cddbcache.h>

using namespace BoCA;

freac::AndroidEngineContext *freac::AndroidEngineContext::instance = NIL;

freac::AndroidEngineContext::AndroidEngineContext(const String &appDir,
						  const String &dataDir,
						  const String &cacheDir,
						  const String &resDir,
						  const String &tempDir,
						  const String &defaultOutputDir) : app(NIL)
{
	instance = this;

	/* Initialize smooth backends (threads/timers/screen/i18n) before constructing GUI::Application or BoCA.
	 */
	S::Init();

	if (appDir != NIL)
	{
		GUI::Application::SetApplicationDirectory(appDir);
		GUI::Application::SetStartupDirectory(appDir);
	}

	if (dataDir != NIL)  S::System::System::SetApplicationDataDirectory(dataDir);
	if (cacheDir != NIL) S::System::System::SetApplicationCacheDirectory(cacheDir);
	if (resDir != NIL)   S::System::System::SetResourcesDirectory(resDir);
	if (tempDir != NIL)  S::System::System::SetTempDirectory(tempDir);

	if (defaultOutputDir != NIL) Config::SettingsEncoderOutputDirectoryDefault = defaultOutputDir;

	app = new GUI::Application(freac::appName);

	/* Initialize BoCA core runtime.
	 */
	BoCA::Init("fre:ac");

	BoCA::Protocol	*debug = BoCA::Protocol::Get("Debug output");

	debug->Write("Starting fre:ac Android core...");

	BoCA::Config	*config = BoCA::Config::Get();
	BoCA::I18n	*i18n	= BoCA::I18n::Get();

	Config::Get();

	String	 language = config->GetStringValue(Config::CategorySettingsID, Config::SettingsLanguageID, Config::SettingsLanguageDefault);

	if (language != NIL) i18n->ActivateLanguage(language);
	else		     i18n->ActivateLanguage("internal");

	config->SetStringValue(Config::CategorySettingsID, Config::SettingsLanguageID, i18n->GetActiveLanguageID());
	config->SetIntValue(Config::CategorySettingsID, Config::SettingsStartCountID, config->GetIntValue(Config::CategorySettingsID, Config::SettingsStartCountID, Config::SettingsStartCountDefault) + 1);
	config->SetStringValue(Config::CategoryTagsID, Config::TagsDefaultCommentID, config->GetStringValue(Config::CategoryTagsID, Config::TagsDefaultCommentID, String(freac::appLongName).Append(" <").Append(freac::website).Append(">")));

	BoCA::Application::Get()->getScreenName.Connect(freac::appLongName);
	BoCA::Application::Get()->getClientName.Connect(freac::appName);
	BoCA::Application::Get()->getClientVersion.Connect(freac::version);

	/* Ensure BoCA does not auto-enable desktop console stdout mode.
	 */
	config->SetIntValue(Config::CategorySettingsID, Config::SettingsEnableConsoleID, False);

	/* Attach headless joblist and start job manager.
	 */
	AndroidJobList::Get();
	JobManager::Start();
}

freac::AndroidEngineContext::~AndroidEngineContext()
{
	BoCA::Protocol	*debug = BoCA::Protocol::Get("Debug output");

	debug->Write("Stopping fre:ac Android core...");

	JobManager::Quit();
	AndroidJobList::Free();

	Component::FreeLockObjects();
	CDDBCache::Free();

	Object::ObjectCleanup();

	Config::Free();

	BoCA::Protocol::Free();
	BoCA::Free();

	if (app != NIL) delete app;

	S::Free();

	instance = NIL;
}

freac::AndroidEngineContext *freac::AndroidEngineContext::Init(const String &appDir,
							       const String &dataDir,
							       const String &cacheDir,
							       const String &resDir,
							       const String &tempDir,
							       const String &defaultOutputDir)
{
	if (instance == NIL) new AndroidEngineContext(appDir, dataDir, cacheDir, resDir, tempDir, defaultOutputDir);

	return instance;
}

Void freac::AndroidEngineContext::Shutdown()
{
	if (instance != NIL) delete instance;
}

freac::AndroidEngineContext *freac::AndroidEngineContext::Get()
{
	return instance;
}
