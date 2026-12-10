 /* The smooth Class Library
  * Copyright (C) 1998-2026 Robert Kausch <robert.kausch@gmx.net>
  *
  * This library is free software; you can redistribute it and/or
  * modify it under the terms of "The Artistic License, Version 2.0".
  *
  * THIS PACKAGE IS PROVIDED "AS IS" AND WITHOUT ANY EXPRESS OR
  * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
  * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE. */

#include <smooth/io/drivers/driver_fd.h>

#include <smooth/io/instream.h>
#include <smooth/io/outstream.h>
#include <smooth/system/system.h>
#include <smooth/templates/buffer.h>
#include <smooth/files/directory.h>
#include <smooth/files/file.h>

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>

#if defined __WIN32__
#	include <io.h>
#	define dup _dup
#	define close _close
#	define read _read
#	define write _write
#	define lseek64 _lseeki64
#	define ftruncate _chsize
#	define fsync _commit
#else
#	include <unistd.h>
#	if !defined __linux__ && !defined __sun && !defined __GNU__
#		define lseek64 lseek
#	endif
#endif

S::Bool S::IO::DriverFD::IsFDURI(const String &uri)
{
	return uri.StartsWith("fd://");
}

S::Int S::IO::DriverFD::ParseFDFromURI(const String &uri)
{
	if (!IsFDURI(uri)) return -1;

	String	 tail = uri.Tail(uri.Length() - 5);
	Int	 sep  = tail.Find("/");

	if (sep >= 0) tail = tail.Head(sep);

	if (tail == NIL) return -1;

	for (Int i = 0; i < tail.Length(); i++)
	{
		if (tail[i] < '0' || tail[i] > '9') return -1;
	}

	return tail.ToInt();
}

S::String S::IO::DriverFD::ResolveToPath(const String &uri)
{
	Int	 fd = ParseFDFromURI(uri);

	if (fd < 0) return uri;

	return String("/proc/self/fd/").Append(String::FromInt(fd));
}

::FILE *S::IO::DriverFD::OpenFILE(const String &uri, const char *mode)
{
	Int	 fd = ParseFDFromURI(uri);

	if (fd < 0)
	{
		/* Ordinary path: honour the platform's Unicode file name handling. */
#ifdef __WIN32__
		return _wfopen(Directory::MakeExtendedPath(File(uri)), String(mode).Append("N"));
#else
		return fopen(uri.ConvertTo("UTF-8"), mode);
#endif
	}

#if defined F_DUPFD_CLOEXEC
	Int	 dupFd = fcntl(fd, F_DUPFD_CLOEXEC, 0);
#else
	Int	 dupFd = dup(fd);
#endif

	if (dupFd < 0) return NIL;

	FILE	*stream = fdopen(dupFd, mode);

	if (stream == NIL) close(dupFd);

	return stream;
}

S::IO::DriverFD::DriverFD(const String &uri, Int mode) : Driver()
{
	stream	    = -1;
	closeStream = False;
	spooled     = False;
	spoolTried  = False;
	seekable    = False;

	Int	 fd = ParseFDFromURI(uri);

	if (fd < 0)
	{
		lastError = IO_ERROR_BADPARAM;

		return;
	}

#if defined F_DUPFD_CLOEXEC
	Int	 dupFd = fcntl(fd, F_DUPFD_CLOEXEC, 0);
#else
	Int	 dupFd = dup(fd);
#endif

	if (dupFd < 0)
	{
		if (errno == EACCES || errno == EBADF) lastError = IO_ERROR_NOACCESS;
		else				       lastError = IO_ERROR_UNEXPECTED;

		return;
	}

	stream	    = dupFd;
	streamID    = uri;
	closeStream = True;

	if (mode == OS_REPLACE)
	{
		ftruncate(stream, 0);
		lseek64(stream, 0, SEEK_SET);
	}
	else if (mode == OS_APPEND)
	{
		Int64	 curSize = GetSize();

		if (curSize >= 0) Seek(curSize);
	}
	else if (mode == IS_READ || mode == (IS_READ | IS_WRITE))
	{
		lseek64(stream, 0, SEEK_SET);
	}
	else
	{
		Close();

		lastError = IO_ERROR_BADPARAM;
	}
}

S::IO::DriverFD::DriverFD(Int iStream, Bool takeOwnership) : Driver()
{
	stream	    = iStream;
	closeStream = takeOwnership;
	spooled     = False;
	spoolTried  = False;
	seekable    = False;

	if (stream < 0) lastError = IO_ERROR_BADPARAM;
}

S::IO::DriverFD::~DriverFD()
{
	Close();
}

S::Int S::IO::DriverFD::ReadData(UnsignedByte *data, Int dataSize)
{
	if (stream == -1 || dataSize <= 0) return 0;

	Int	 total = 0;

	while (total < dataSize)
	{
		ssize_t	 bytes = read(stream, data + total, dataSize - total);

		if (bytes > 0)
		{
			total += bytes;
		}
		else if (bytes == 0)
		{
			break;
		}
		else if (errno != EINTR)
		{
			return total > 0 ? total : -1;
		}
	}

	return total;
}

S::Int S::IO::DriverFD::WriteData(const UnsignedByte *data, Int dataSize)
{
	if (stream == -1 || dataSize <= 0) return 0;

	Int	 total = 0;

	while (total < dataSize)
	{
		ssize_t	 bytes = write(stream, data + total, dataSize - total);

		if (bytes > 0)
		{
			total += bytes;
		}
		else if (errno != EINTR)
		{
			return total > 0 ? total : -1;
		}
	}

	return total;
}

S::Int64 S::IO::DriverFD::Seek(Int64 newPos)
{
	if (stream == -1) return -1;

	if (!seekable && !EnsureSpooled()) return -1;

	return lseek64(stream, newPos, SEEK_SET);
}

/* SAF providers such as Google Drive or Downloads hand out pipes, which are not seekable.
 * Spool the remaining stream into a temp file once so that decoders can probe and rewind.
 */
S::Bool S::IO::DriverFD::EnsureSpooled() const
{
	if (seekable)    return True;
	if (spoolTried)  return spooled;

	DriverFD	*self = const_cast<DriverFD *>(this);

	self->spoolTried = True;

	if (lseek64(stream, 0, SEEK_CUR) >= 0 && lseek64(stream, 0, SEEK_END) >= 0 && lseek64(stream, 0, SEEK_SET) >= 0)
	{
		self->seekable = True;

		return True;
	}

	/* Not seekable: drain into a temp file. */
	String	 tmpDir = System::System::GetTempDirectory();
	String	 tmpName;
	Int	 tmpFd = -1;

	for (Int attempt = 0; attempt < 16; attempt++)
	{
		tmpName = String(tmpDir).Append("freac-fdspool-").Append(String::FromInt(getpid())).Append("-").Append(String::FromInt(attempt)).Append(".tmp");

		tmpFd = open(tmpName.ConvertTo("UTF-8"), O_RDWR | O_CREAT | O_EXCL, 0600);

		if (tmpFd >= 0) break;
	}

	if (tmpFd < 0) return False;

	Buffer<UnsignedByte>	 buffer(65536);

	while (True)
	{
		ssize_t	 bytes = read(stream, buffer, buffer.Size());

		if (bytes == 0)  break;
		if (bytes <  0)  { if (errno == EINTR) continue; close(tmpFd); unlink(tmpName.ConvertTo("UTF-8")); return False; }

		ssize_t	 written = 0;

		while (written < bytes)
		{
			ssize_t	 n = write(tmpFd, buffer + written, bytes - written);

			if (n <= 0) { if (n < 0 && errno == EINTR) continue; close(tmpFd); unlink(tmpName.ConvertTo("UTF-8")); return False; }

			written += n;
		}
	}

	lseek64(tmpFd, 0, SEEK_SET);

	if (closeStream) close(stream);

	self->stream	= tmpFd;
	self->closeStream = True;
	self->spooled	= True;
	self->seekable	= True;
	self->spoolPath	= tmpName;

	return True;
}

S::Bool S::IO::DriverFD::Truncate(Int64 newSize)
{
	if (stream == -1 || ftruncate(stream, newSize) != 0) return False;

	return True;
}

S::Bool S::IO::DriverFD::Flush()
{
	if (stream == -1 || fsync(stream) != 0) return False;

	return True;
}

S::Bool S::IO::DriverFD::Close()
{
	if (stream == -1) return False;

	Bool	 result = True;

	if (closeStream && close(stream) != 0) result = False;

	if (spoolPath != NIL) { unlink(spoolPath.ConvertTo("UTF-8")); spoolPath = NIL; }

	stream	    = -1;
	closeStream = False;
	spooled	    = False;
	seekable    = False;

	return result;
}

S::Int64 S::IO::DriverFD::GetSize() const
{
	if (stream == -1) return -1;

	struct stat	 info;

	if (fstat(stream, &info) == 0 && S_ISREG(info.st_mode)) return info.st_size;

	if (!seekable && !EnsureSpooled()) return -1;

	if (fstat(stream, &info) == 0 && S_ISREG(info.st_mode)) return info.st_size;

	Int64	 oldPos = GetPos();
	Int64	 curSize = lseek64(stream, 0, SEEK_END);

	if (oldPos >= 0) lseek64(stream, oldPos, SEEK_SET);

	return curSize;
}

S::Int64 S::IO::DriverFD::GetPos() const
{
	if (stream == -1) return -1;

	return lseek64(stream, 0, SEEK_CUR);
}
