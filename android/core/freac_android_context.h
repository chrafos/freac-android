#ifndef H_FREAC_ANDROID_ENGINE_CONTEXT
#define H_FREAC_ANDROID_ENGINE_CONTEXT

#include <smooth.h>
#include <boca.h>

#include "host_callbacks.h"
#include "android_joblist.h"
#include "splitter_engine.h"
#include "cddb_service.h"

using namespace smooth;

namespace freac
{
	/* Headless initialization & lifecycle manager for freac_core on Android.
	 * Replaces freacGUI/freacCommandline as the BoCA + JobManager + AndroidJobList owner.
	 */
	class AndroidEngineContext : public Object
	{
		private:
			static AndroidEngineContext	*instance;
			GUI::Application		*app;
		public:
							 AndroidEngineContext(const String &appDir,
									      const String &dataDir,
									      const String &cacheDir,
									      const String &resDir,
									      const String &tempDir,
									      const String &defaultOutputDir);
			virtual				~AndroidEngineContext();

			static AndroidEngineContext	*Init(const String &appDir,
							      const String &dataDir,
							      const String &cacheDir,
							      const String &resDir,
							      const String &tempDir,
							      const String &defaultOutputDir);
			static Void			 Shutdown();
			static AndroidEngineContext	*Get();
	};
};

#endif
