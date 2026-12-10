#include "cddb_service.h"
#include "host_callbacks.h"

#include <config.h>
#include <cddb/cddblocal.h>
#include <cddb/cddbremote.h>
#include <cddb/cddbcache.h>

using namespace BoCA;

Bool freac::CDDBService::QueryBackend(CDDB &cddb, const String &queryString, CDDBInfo &outInfo, String &outError, Bool &outFatalError)
{
	BoCA::Config	*config = BoCA::Config::Get();
	BoCA::I18n	*i18n	= BoCA::I18n::Get();

	i18n->SetContext("CDDB::Query");

	outError      = NIL;
	outFatalError = False;

	if (!cddb.ConnectToServer())
	{
		outFatalError = True;
		outError      = i18n->TranslateString("Some error occurred trying to connect to the freedb server.", "CDDB::Query::Errors");

		return False;
	}

	Int		 result	  = cddb.Query(queryString);
	String		 category;
	UnsignedInt32	 discID	  = 0;
	Bool		 fuzzy	  = False;

	if (result == QUERY_RESULT_NONE)
	{
		outError = i18n->TranslateString("%1:", "Characters").Replace("%1", queryString.SubString(11, 8)).Append(" ").Append(i18n->TranslateString("No freedb entry for this disc.")).Append("\n\n").Append(queryString);
	}
	else if (result == QUERY_RESULT_SINGLE)
	{
		category = cddb.GetNthCategory(0);
		discID	 = cddb.GetNthDiscID(0);
	}
	else if (result == QUERY_RESULT_MULTIPLE || result == QUERY_RESULT_FUZZY)
	{
		if (result == QUERY_RESULT_FUZZY) fuzzy = True;

		if (config->GetIntValue(Config::CategoryFreedbID, Config::FreedbAutoSelectID, Config::FreedbAutoSelectDefault) ||
		    cddb.GetNumberOfMatches() <= 1)
		{
			category = cddb.GetNthCategory(0);
			discID	 = cddb.GetNthDiscID(0);
		}
		else
		{
			Array<String>		 categories;
			Array<String>		 titles;
			Array<UnsignedInt32>	 discIDs;

			for (Int i = 0; i < cddb.GetNumberOfMatches(); i++)
			{
				categories.Add(cddb.GetNthCategory(i));
				titles.Add(cddb.GetNthTitle(i));
				discIDs.Add(cddb.GetNthDiscID(i));
			}

			Int	 index = AndroidHost::SelectCDDBMatch(categories, titles, discIDs, fuzzy);

			if (index >= 0 && index < cddb.GetNumberOfMatches())
			{
				category = cddb.GetNthCategory(index);
				discID	 = cddb.GetNthDiscID(index);
			}
		}
	}

	Bool	 readError = False;

	if (category != NIL && discID != 0)
	{
		if (!cddb.Read(category, discID, outInfo)) readError = True;

		if (fuzzy && !readError)
		{
			outInfo.revision = -1;

			outInfo.UpdateFromQueryString(queryString);
		}
	}

	if (readError || result == QUERY_RESULT_ERROR)
	{
		outFatalError = True;
		outError      = i18n->TranslateString("Some error occurred trying to connect to the freedb server.", "CDDB::Query::Errors");
	}

	cddb.CloseConnection();

	return (category != NIL && discID != 0 && !readError);
}

freac::CDDBInfo freac::CDDBService::QueryByString(const String &queryString, Bool autoQuery, String *outError, Bool *outFatalError)
{
	BoCA::Config	*config = BoCA::Config::Get();
	CDDBInfo	 cdInfo;

	if (config->GetIntValue(Config::CategoryFreedbID, Config::FreedbEnableCacheID, Config::FreedbEnableCacheDefault))
	{
		cdInfo = CDDBCache::Get()->GetCacheEntry(queryString);

		if (cdInfo != NIL) return cdInfo;
	}

	Bool	 enableLocal  = config->GetIntValue(Config::CategoryFreedbID, Config::FreedbEnableLocalID, Config::FreedbEnableLocalDefault);
	Bool	 enableRemote = config->GetIntValue(Config::CategoryFreedbID, Config::FreedbEnableRemoteID, Config::FreedbEnableRemoteDefault);

	String	 errorString;
	Bool	 fatalError = False;
	Bool	 ok	    = False;

	if (enableLocal)
	{
		CDDBLocal	 cddbLocal;

		ok = QueryBackend(cddbLocal, queryString, cdInfo, errorString, fatalError);
	}

	if (!ok && enableRemote)
	{
		CDDBRemote	 cddbRemote;

		ok = QueryBackend(cddbRemote, queryString, cdInfo, errorString, fatalError);
	}

	if (ok && cdInfo != NIL) CDDBCache::Get()->AddCacheEntry(cdInfo);

	if (!ok && errorString != NIL)
	{
		if (fatalError || !autoQuery || config->GetIntValue(Config::CategoryFreedbID, Config::FreedbDisplayNotFoundID, Config::FreedbDisplayNotFoundDefault))
		{
			AndroidHost::NotifyCDDBError(queryString, errorString);
		}
	}

	if (outError != NIL)	  *outError      = errorString;
	if (outFatalError != NIL) *outFatalError = fatalError;

	return cdInfo;
}

freac::CDDBInfo freac::CDDBService::QueryCDDB(const Track &track, Bool autoQuery)
{
	String	 queryString = CDDB::QueryStringFromMCDI(track.GetInfo().mcdi);

	return QueryByString(queryString, autoQuery);
}

Bool freac::CDDBService::SubmitCDDB(const CDDBInfo &info)
{
	BoCA::Config	*config = BoCA::Config::Get();

	if (config->GetIntValue(Config::CategoryFreedbID, Config::FreedbEnableLocalID, Config::FreedbEnableLocalDefault))
	{
		CDDBLocal().Submit(info);
	}

	if (config->GetIntValue(Config::CategoryFreedbID, Config::FreedbEnableRemoteID, Config::FreedbEnableRemoteDefault))
	{
		return CDDBRemote().Submit(info);
	}

	return True;
}
