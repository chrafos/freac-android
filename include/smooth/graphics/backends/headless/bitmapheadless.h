 /* The smooth Class Library
  * Copyright (C) 1998-2026 Robert Kausch <robert.kausch@gmx.net>
  *
  * This library is free software; you can redistribute it and/or
  * modify it under the terms of "The Artistic License, Version 2.0".
  *
  * THIS PACKAGE IS PROVIDED "AS IS" AND WITHOUT ANY EXPRESS OR
  * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
  * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE. */

#ifndef H_OBJSMOOTH_BITMAPHEADLESS
#define H_OBJSMOOTH_BITMAPHEADLESS

namespace smooth
{
	namespace GUI
	{
		class BitmapHeadless;
	};
};

#include "../bitmapbackend.h"

namespace smooth
{
	namespace GUI
	{
		const Short	 BITMAP_HEADLESS = 10;

		/* Headless RGBA/RGB in-memory BitmapBackend for Android/non-X11 builds.
		 * Preserves album art dimensions, depth, and pixel bytes for BoCA/fre:ac
		 * without Cairo, X11, or Win32 GDI dependencies.
		 */
		class BitmapHeadless : public BitmapBackend
		{
			public:
						 BitmapHeadless(Void * = NIL);
						 BitmapHeadless(const Size &, Int);
						 BitmapHeadless(const int);
						 BitmapHeadless(const BitmapHeadless &);

						~BitmapHeadless();

				Bool		 CreateBitmap(const Size &, Int);
				Bool		 DeleteBitmap();

				Bool		 SetPixel(const Point &, const Color &);
				Color		 GetPixel(const Point &) const;

				BitmapBackend &operator =(const BitmapBackend &);

				Bool operator	 ==(const int) const;
				Bool operator	 !=(const int) const;
		};
	};
};

#endif
