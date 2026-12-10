#ifndef H_FREAC_ANDROID_CDDB_SERVICE
#define H_FREAC_ANDROID_CDDB_SERVICE

#include <smooth.h>
#include <boca.h>

#include <cddb/cddb.h>
#include <cddb/cddbinfo.h>

using namespace smooth;

namespace freac
{
	/* Headless CDDB query/submit service replacing cddbQueryDlg::QueryCDDB
	 * and cddbBatch/cddbSubmit GUI coupling on Android.
	 */
	class CDDBService
	{
		private:
			static Bool	 QueryBackend(CDDB &cddb, const String &queryString, CDDBInfo &outInfo, String &outError, Bool &outFatalError);
		public:
			static CDDBInfo	 QueryCDDB(const BoCA::Track &track, Bool autoQuery = False);
			static CDDBInfo	 QueryByString(const String &queryString, Bool autoQuery = False, String *outError = NIL, Bool *outFatalError = NIL);
			static Bool	 SubmitCDDB(const CDDBInfo &info);
	};
};

#endif
