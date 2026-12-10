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

#ifndef H_BOCA_OUTPUT_AAUDIO
#define H_BOCA_OUTPUT_AAUDIO

#include <boca.h>
#include <aaudio/AAudio.h>

#include <atomic>
#include <vector>

BoCA_BEGIN_COMPONENT(OutputAAudio)

namespace BoCA
{
	class OutputAAudio : public CS::OutputComponent
	{
		private:
			AAudioStream		*stream;

			std::vector<uint8_t>	 ringBuffer;
			std::atomic<size_t>	 ringCapacity;
			std::atomic<size_t>	 readPos;
			std::atomic<size_t>	 writePos;

			std::atomic<bool>	 paused;
			std::atomic<bool>	 finished;
			std::atomic<bool>	 streamError;

			uint32_t		 frameBytes;
			uint32_t		 inputBits;
			uint32_t		 channels;
			bool			 inputFloat;
			bool			 convertU8ToS16;
			bool			 convertS32ToFloat;

			static aaudio_data_callback_result_t DataCallback(AAudioStream *, void *, void *, int32_t);
			static void			     ErrorCallback(AAudioStream *, void *, aaudio_result_t);

			aaudio_data_callback_result_t	     OnAudioReady(void *, int32_t);
			void				     OnStreamError(aaudio_result_t);

			size_t				     AvailableRead() const;
			size_t				     AvailableWrite() const;
			bool				     OpenStream();
		public:
			static const String	&GetComponentSpecs();

						 OutputAAudio();
						~OutputAAudio();

			Bool			 Activate();
			Bool			 Deactivate();

			Int			 WriteData(Buffer<UnsignedByte> &);
			Bool			 Finish();

			Int			 CanWrite();

			Int			 SetPause(Bool);
			Bool			 IsPlaying();
	};
};

BoCA_DEFINE_OUTPUT_COMPONENT(OutputAAudio)

BoCA_END_COMPONENT(OutputAAudio)

#endif
