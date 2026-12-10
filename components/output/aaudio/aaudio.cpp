 /* BoCA - BonkEnc Component Architecture
  * Copyright (C) 2007-2026 Robert Kausch <robert.kausch@freac.org>
  *
  * This program is free software; you can redistribute it and/or
  * modify it under the terms of the GNU General Public License as
  * published by the Free Software Foundation, either version 2 of
  * the License, or (at your option) any later version.
  *
  * THIS PACKAGE IS PROVIDED "AS IS" AND WITHOUT ANY EXPRESS OR
  * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
  * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE. */

#include <algorithm>
#include <cstring>

#include "aaudio.h"

const String &BoCA::OutputAAudio::GetComponentSpecs()
{
	static String	 componentSpecs = "				\
									\
	  <?xml version=\"1.0\" encoding=\"UTF-8\"?>			\
	  <component>							\
	    <name>AAudio Output Plugin</name>				\
	    <version>1.0</version>					\
	    <id>aaudio-out</id>						\
	    <type>output</type>						\
	    <input bits=\"8\" signed=\"false\"/>			\
	    <input bits=\"16,32\"/>					\
	    <input float=\"true\"/>					\
	  </component>							\
									\
	";

	return componentSpecs;
}

BoCA::OutputAAudio::OutputAAudio()
{
	stream		  = NIL;
	ringCapacity	  = 0;
	readPos		  = 0;
	writePos	  = 0;
	paused		  = false;
	finished	  = false;
	streamError	  = false;
	frameBytes	  = 0;
	inputBits	  = 16;
	channels	  = 2;
	inputFloat	  = false;
	convertU8ToS16	  = false;
	convertS32ToFloat = false;
}

BoCA::OutputAAudio::~OutputAAudio()
{
	Deactivate();
}

size_t BoCA::OutputAAudio::AvailableRead() const
{
	const size_t	 cap = ringCapacity.load(std::memory_order_relaxed);
	if (cap == 0) return 0;

	const size_t	 r = readPos.load(std::memory_order_relaxed);
	const size_t	 w = writePos.load(std::memory_order_acquire);

	return (w >= r) ? (w - r) : (cap - r + w);
}

size_t BoCA::OutputAAudio::AvailableWrite() const
{
	const size_t	 cap = ringCapacity.load(std::memory_order_relaxed);
	if (cap <= frameBytes) return 0;

	const size_t	 used = AvailableRead();
	const size_t	 freeBytes = (cap - frameBytes) - used;

	return freeBytes - (freeBytes % frameBytes);
}

bool BoCA::OutputAAudio::OpenStream()
{
	const Format	&format = track.GetFormat();

	channels   = std::max<uint32_t>(1, format.channels);
	inputBits  = format.bits;
	inputFloat = format.fp;

	convertU8ToS16	  = (inputBits == 8 && !inputFloat);
	convertS32ToFloat = (inputBits == 32 && !inputFloat);

	aaudio_format_t	 aaudioFormat = AAUDIO_FORMAT_PCM_I16;
	uint32_t	 outSampleBytes = 2;

	if (inputFloat || convertS32ToFloat)
	{
		aaudioFormat   = AAUDIO_FORMAT_PCM_FLOAT;
		outSampleBytes = 4;
	}
	else if (inputBits == 16 || convertU8ToS16)
	{
		aaudioFormat   = AAUDIO_FORMAT_PCM_I16;
		outSampleBytes = 2;
	}

	frameBytes = channels * outSampleBytes;

	/* Allocate ~250 ms lock-free SPSC ring buffer aligned to frameBytes.
	 */
	const size_t	 bufferFrames = std::max<size_t>(4096, format.rate / 4);
	const size_t	 cap = (bufferFrames + 1) * frameBytes;

	ringBuffer.assign(cap, 0);
	ringCapacity.store(cap, std::memory_order_relaxed);
	readPos.store(0, std::memory_order_relaxed);
	writePos.store(0, std::memory_order_relaxed);

	AAudioStreamBuilder	*builder = NIL;

	if (AAudio_createStreamBuilder(&builder) != AAUDIO_OK || builder == NIL) return false;

	AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
	AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_SHARED);
	AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_NONE);
#if __ANDROID_API__ >= 28
	AAudioStreamBuilder_setUsage(builder, AAUDIO_USAGE_MEDIA);
	AAudioStreamBuilder_setContentType(builder, AAUDIO_CONTENT_TYPE_MUSIC);
#endif
	AAudioStreamBuilder_setSampleRate(builder, format.rate);
	AAudioStreamBuilder_setChannelCount(builder, static_cast<int32_t>(channels));
	AAudioStreamBuilder_setFormat(builder, aaudioFormat);
	AAudioStreamBuilder_setDataCallback(builder, &OutputAAudio::DataCallback, this);
	AAudioStreamBuilder_setErrorCallback(builder, &OutputAAudio::ErrorCallback, this);

	aaudio_result_t	 result = AAudioStreamBuilder_openStream(builder, &stream);

	AAudioStreamBuilder_delete(builder);

	if (result != AAUDIO_OK || stream == NIL)
	{
		stream = NIL;
		return false;
	}

	/* Set a generous buffer size to prevent underruns on background playback.
	 */
	const int32_t	 framesPerBurst = AAudioStream_getFramesPerBurst(stream);
	if (framesPerBurst > 0) AAudioStream_setBufferSizeInFrames(stream, framesPerBurst * 4);

	if (AAudioStream_requestStart(stream) != AAUDIO_OK)
	{
		AAudioStream_close(stream);
		stream = NIL;
		return false;
	}

	return true;
}

Bool BoCA::OutputAAudio::Activate()
{
	paused	    = false;
	finished    = false;
	streamError = false;

	if (!OpenStream())
	{
		errorState  = True;
		errorString = "Could not open AAudio output stream.";
		return False;
	}

	return True;
}

Bool BoCA::OutputAAudio::Deactivate()
{
	if (stream != NIL)
	{
		AAudioStream_requestStop(stream);
		AAudioStream_close(stream);
		stream = NIL;
	}

	ringCapacity.store(0, std::memory_order_relaxed);
	ringBuffer.clear();

	return True;
}

Int BoCA::OutputAAudio::WriteData(Buffer<UnsignedByte> &data)
{
	if (stream == NIL || streamError.load(std::memory_order_acquire))
	{
		if (streamError.load(std::memory_order_acquire))
		{
			/* Recover stream on device route disconnect (e.g. headphones unplugged).
			 */
			Deactivate();
			streamError = false;
			if (!OpenStream()) return 0;
		}
		else
		{
			return 0;
		}
	}

	const uint8_t	*srcBytes   = static_cast<const uint8_t *>(data);
	const size_t	 inBytes    = static_cast<size_t>(data.Size());
	const size_t	 inFrameSz  = channels * (inputBits / 8);

	if (inFrameSz == 0 || inBytes < inFrameSz) return 0;

	const size_t	 inFrames   = inBytes / inFrameSz;
	const size_t	 availBytes = AvailableWrite();
	const size_t	 maxFrames  = availBytes / frameBytes;
	const size_t	 framesToWrite = std::min(inFrames, maxFrames);

	if (framesToWrite == 0) return 0;

	const size_t	 bytesToWrite = framesToWrite * frameBytes;
	const size_t	 cap = ringCapacity.load(std::memory_order_relaxed);
	size_t		 w   = writePos.load(std::memory_order_relaxed);

	if (!convertU8ToS16 && !convertS32ToFloat)
	{
		const size_t	 first = std::min(bytesToWrite, cap - w);
		std::memcpy(ringBuffer.data() + w, srcBytes, first);
		if (bytesToWrite > first) std::memcpy(ringBuffer.data(), srcBytes + first, bytesToWrite - first);
	}
	else if (convertU8ToS16)
	{
		const size_t	 samples = framesToWrite * channels;
		for (size_t i = 0; i < samples; i++)
		{
			const int16_t	 s = static_cast<int16_t>((static_cast<int>(srcBytes[i]) - 128) << 8);
			const size_t	 pos = (w + i * 2) % cap;
			std::memcpy(ringBuffer.data() + pos, &s, 2);
		}
	}
	else if (convertS32ToFloat)
	{
		const int32_t	*src32 = reinterpret_cast<const int32_t *>(srcBytes);
		const size_t	 samples = framesToWrite * channels;
		constexpr float	 invScale = 1.0f / 2147483648.0f;
		for (size_t i = 0; i < samples; i++)
		{
			const float	 f = static_cast<float>(src32[i]) * invScale;
			const size_t	 pos = (w + i * 4) % cap;
			std::memcpy(ringBuffer.data() + pos, &f, 4);
		}
	}

	writePos.store((w + bytesToWrite) % cap, std::memory_order_release);

	return static_cast<Int>(framesToWrite * inFrameSz);
}

Bool BoCA::OutputAAudio::Finish()
{
	if (stream == NIL) return False;

	finished.store(true, std::memory_order_release);

	return True;
}

Int BoCA::OutputAAudio::CanWrite()
{
	if (stream == NIL || paused.load(std::memory_order_acquire)) return 0;

	const size_t	 inFrameSz = channels * (inputBits / 8);
	if (inFrameSz == 0 || frameBytes == 0) return 0;

	const size_t	 outFramesAvail = AvailableWrite() / frameBytes;

	return static_cast<Int>(outFramesAvail * inFrameSz);
}

Int BoCA::OutputAAudio::SetPause(Bool pause)
{
	if (stream == NIL) return Error();

	if (pause)
	{
		paused.store(true, std::memory_order_release);
		AAudioStream_requestPause(stream);
	}
	else
	{
		paused.store(false, std::memory_order_release);
		AAudioStream_requestStart(stream);
	}

	return Success();
}

Bool BoCA::OutputAAudio::IsPlaying()
{
	if (stream == NIL) return False;

	return AvailableRead() > 0;
}

aaudio_data_callback_result_t BoCA::OutputAAudio::DataCallback(AAudioStream *, void *userData, void *audioData, int32_t numFrames)
{
	return static_cast<OutputAAudio *>(userData)->OnAudioReady(audioData, numFrames);
}

void BoCA::OutputAAudio::ErrorCallback(AAudioStream *, void *userData, aaudio_result_t error)
{
	static_cast<OutputAAudio *>(userData)->OnStreamError(error);
}

aaudio_data_callback_result_t BoCA::OutputAAudio::OnAudioReady(void *audioData, int32_t numFrames)
{
	const size_t	 requestedBytes = static_cast<size_t>(numFrames) * frameBytes;
	uint8_t		*dst = static_cast<uint8_t *>(audioData);

	if (paused.load(std::memory_order_acquire) || requestedBytes == 0)
	{
		std::memset(dst, 0, requestedBytes);
		return AAUDIO_CALLBACK_RESULT_CONTINUE;
	}

	const size_t	 cap   = ringCapacity.load(std::memory_order_relaxed);
	const size_t	 avail = AvailableRead();
	const size_t	 copyBytes = std::min(requestedBytes, avail);

	if (copyBytes > 0 && cap > 0)
	{
		const size_t	 r = readPos.load(std::memory_order_relaxed);
		const size_t	 first = std::min(copyBytes, cap - r);

		std::memcpy(dst, ringBuffer.data() + r, first);
		if (copyBytes > first) std::memcpy(dst + first, ringBuffer.data(), copyBytes - first);

		readPos.store((r + copyBytes) % cap, std::memory_order_release);
	}

	if (copyBytes < requestedBytes)
	{
		std::memset(dst + copyBytes, 0, requestedBytes - copyBytes);
	}

	if (finished.load(std::memory_order_acquire) && AvailableRead() == 0)
	{
		return AAUDIO_CALLBACK_RESULT_STOP;
	}

	return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

void BoCA::OutputAAudio::OnStreamError(aaudio_result_t)
{
	streamError.store(true, std::memory_order_release);
}
