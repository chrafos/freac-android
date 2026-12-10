 /* The smooth Class Library
  * Copyright (C) 1998-2026 Robert Kausch <robert.kausch@gmx.net>
  *
  * This library is free software; you can redistribute it and/or
  * modify it under the terms of "The Artistic License, Version 2.0".
  *
  * THIS PACKAGE IS PROVIDED "AS IS" AND WITHOUT ANY EXPRESS OR
  * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
  * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE. */

#include <smooth/graphics/backends/headless/bitmapheadless.h>
#include <smooth/graphics/color.h>

#include <string.h>

S::GUI::BitmapBackend *CreateBitmapHeadless_pV(S::Void *iBitmap)
{
	return new S::GUI::BitmapHeadless(iBitmap);
}

S::GUI::BitmapBackend *CreateBitmapHeadless_crSI(const S::GUI::Size &iSize, S::Int iDepth)
{
	return new S::GUI::BitmapHeadless(iSize, iDepth);
}

S::GUI::BitmapBackend *CreateBitmapHeadless_cI(const int nil)
{
	return new S::GUI::BitmapHeadless(nil);
}

S::GUI::BitmapBackend *CreateBitmapHeadless_crB(const S::GUI::BitmapBackend &iBitmap)
{
	return new S::GUI::BitmapHeadless((const S::GUI::BitmapHeadless &) iBitmap);
}

S::Int	 bitmapHeadlessTmp_pV	= S::GUI::BitmapBackend::SetBackend(&CreateBitmapHeadless_pV);
S::Int	 bitmapHeadlessTmp_crSI	= S::GUI::BitmapBackend::SetBackend(&CreateBitmapHeadless_crSI);
S::Int	 bitmapHeadlessTmp_cI	= S::GUI::BitmapBackend::SetBackend(&CreateBitmapHeadless_cI);
S::Int	 bitmapHeadlessTmp_crB	= S::GUI::BitmapBackend::SetBackend(&CreateBitmapHeadless_crB);

S::GUI::BitmapHeadless::BitmapHeadless(Void *iBitmap)
{
	type  = BITMAP_HEADLESS;
	bytes = NIL;
}

S::GUI::BitmapHeadless::BitmapHeadless(const Size &iSize, Int iDepth)
{
	type  = BITMAP_HEADLESS;
	bytes = NIL;

	CreateBitmap(iSize, iDepth);
}

S::GUI::BitmapHeadless::BitmapHeadless(const int nil)
{
	type  = BITMAP_HEADLESS;
	bytes = NIL;
}

S::GUI::BitmapHeadless::BitmapHeadless(const BitmapHeadless &iBitmap)
{
	type  = BITMAP_HEADLESS;
	bytes = NIL;

	*this = iBitmap;
}

S::GUI::BitmapHeadless::~BitmapHeadless()
{
	DeleteBitmap();
}

S::Bool S::GUI::BitmapHeadless::CreateBitmap(const Size &nSize, Int nDepth)
{
	DeleteBitmap();

	if (nSize.cx <= 0 || nSize.cy <= 0) return False;

	if (nDepth == -1)		  nDepth = 24;
	if (nDepth != 24 && nDepth != 32) nDepth = 24;

	Int	 stride = nSize.cx * (nDepth / 8);
	Int	 total	= stride * nSize.cy;

	bytes = new UnsignedByte [total];
	memset(bytes, 0, total);

	size  = nSize;
	depth = nDepth;
	bpp   = depth;
	align = 1;

	return True;
}

S::Bool S::GUI::BitmapHeadless::DeleteBitmap()
{
	if (bytes != NIL)
	{
		delete [] (UnsignedByte *) bytes;

		bytes = NIL;
	}

	size  = Size(0, 0);
	depth = 0;
	bpp   = 0;
	align = 0;

	return True;
}

S::Bool S::GUI::BitmapHeadless::SetPixel(const Point &point, const Color &iColor)
{
	if (bytes == NIL || point.x < 0 || point.y < 0 || point.x >= size.cx || point.y >= size.cy) return False;

	Color		 color	= iColor.ConvertTo(Color::RGBA);
	UnsignedByte	*data	= (UnsignedByte *) bytes;
	Int		 stride = size.cx * (depth / 8);
	Int		 offset = point.y * stride + point.x * (depth / 8);

	data[offset + 0] =  color	 & 255;
	data[offset + 1] = (color >>  8) & 255;
	data[offset + 2] = (color >> 16) & 255;

	if (depth == 32) data[offset + 3] = (color >> 24) & 255;

	return True;
}

S::GUI::Color S::GUI::BitmapHeadless::GetPixel(const Point &point) const
{
	if (bytes == NIL || point.x < 0 || point.y < 0 || point.x >= size.cx || point.y >= size.cy) return 0;

	const UnsignedByte	*data	= (const UnsignedByte *) bytes;
	Int			 stride = size.cx * (depth / 8);
	Int			 offset = point.y * stride + point.x * (depth / 8);

	if (depth == 32) return Color(data[offset + 3] << 24 | data[offset + 2] << 16 | data[offset + 1] << 8 | data[offset + 0], Color::RGBA);
	else		 return Color(			       data[offset + 2] << 16 | data[offset + 1] << 8 | data[offset + 0], Color::RGB);
}

S::GUI::BitmapBackend &S::GUI::BitmapHeadless::operator =(const BitmapBackend &newBitmap)
{
	if (&newBitmap == this) return *this;

	DeleteBitmap();

	const Size	&newSize = newBitmap.GetSize();

	if (newBitmap.GetBytes() != NIL && newSize.cx > 0 && newSize.cy > 0)
	{
		if (CreateBitmap(newSize, newBitmap.GetDepth()))
		{
			Int	 total = newSize.cx * newSize.cy * (depth / 8);

			memcpy(bytes, newBitmap.GetBytes(), total);
		}
	}

	return *this;
}

S::Bool S::GUI::BitmapHeadless::operator ==(const int nil) const
{
	return (bytes == NIL);
}

S::Bool S::GUI::BitmapHeadless::operator !=(const int nil) const
{
	return (bytes != NIL);
}
