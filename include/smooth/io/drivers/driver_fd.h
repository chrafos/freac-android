 /* The smooth Class Library
  * Copyright (C) 1998-2026 Robert Kausch <robert.kausch@gmx.net>
  *
  * This library is free software; you can redistribute it and/or
  * modify it under the terms of "The Artistic License, Version 2.0".
  *
  * THIS PACKAGE IS PROVIDED "AS IS" AND WITHOUT ANY EXPRESS OR
  * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
  * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE. */

#ifndef H_OBJSMOOTH_DRIVER_FD
#define H_OBJSMOOTH_DRIVER_FD

namespace smooth
{
	namespace IO
	{
		class DriverFD;
	};
};

#include "../../definitions.h"
#include "../driver.h"

#include <stdio.h>

namespace smooth
{
	namespace IO
	{
		/* Stream driver wrapping an Android/POSIX file descriptor or "fd://<num>" URI.
		 * Note: ParcelFileDescriptor ownership remains in Java/Kotlin unless closeOnExit is true;
		 * DriverFD duplicates the descriptor via dup(fd) with FD_CLOEXEC so native streams close safely.
		 */
		class SMOOTHAPI DriverFD : public Driver
		{
			private:
				Int	 stream;
				Bool	 closeStream;

				/* Non-seekable SAF providers (cloud/document) hand out pipes. When that
				 * happens we spool the stream into a temp file so decoders can seek.
				 */
				mutable Bool	 spooled;
				mutable Bool	 spoolTried;
				mutable Bool	 seekable;
				mutable String	 spoolPath;

				Bool		 EnsureSpooled() const;
			public:
				static Bool	 IsFDURI(const String &);
				static Int	 ParseFDFromURI(const String &);

				/* Maps fd://<num> to /proc/self/fd/<num> so stdio-based code can open
				 * SAF streams as ordinary paths. Returns the input unchanged otherwise.
				 */
				static String	 ResolveToPath(const String &);

				/* Opens a stdio FILE for a file name or fd:// URI. For SAF descriptors the
				 * descriptor is duplicated and wrapped with fdopen, so pipe-backed
				 * providers work too. Returns NIL on failure.
				 */
				static ::FILE	*OpenFILE(const String &uri, const char *mode);

						 DriverFD(const String &, Int);
						 DriverFD(Int, Bool = False);
						~DriverFD();

				Int		 ReadData(UnsignedByte *, Int);
				Int		 WriteData(const UnsignedByte *, Int);

				Int64		 Seek(Int64);

				Bool		 Truncate(Int64);
				Bool		 Flush();

				Bool		 Close();

				Int64		 GetSize() const;
				Int64		 GetPos() const;
		};
	};
};

#endif
