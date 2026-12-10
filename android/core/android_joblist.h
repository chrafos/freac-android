#ifndef H_FREAC_ANDROID_JOBLIST
#define H_FREAC_ANDROID_JOBLIST

#include <smooth.h>
#include <boca.h>

using namespace smooth;

namespace freac
{
	/* Headless replacement for GUI::ListBox-backed freac::JobList on Android.
	 * Preserves 100% BoCA::JobList signal/callback parity for AddFiles, AddFolders,
	 * AddTracks, JobConvert, RemoveAll, RemoveDisc, Player, and SplitterEngine.
	 */
	class AndroidJobList : public Object
	{
		private:
			static AndroidJobList	*instance;

			Array<BoCA::Track>	 tracks;
			Array<Bool>		 marked;

			Int			 selectedIndex;

			Threads::Mutex		 mutex;

			Bool			 AddTrack(const BoCA::Track &);
			Bool			 RemoveTrack(const BoCA::Track &);
			Void			 UpdateTrackInfo(const BoCA::Track &);

			Void			 FindTracksByPattern(Array<String> &, const String &, const String &, Bool) const;

			Int			 FindTrackIndex(const BoCA::Track &) const;
		public:
						 AndroidJobList();
			virtual			~AndroidJobList();

			static AndroidJobList	*Get();
			static Void		 Free();

			Int			 GetNOfTracks() const;
			const BoCA::Track	&GetNthTrack(Int) const;
			Bool			 IsNthTrackMarked(Int) const;
			Void			 SetNthTrackMarked(Int, Bool);

			const Array<BoCA::Track> *GetTrackList();
			Array<BoCA::Track>	 GetMarkedTracks();

			Bool			 RemoveNthTrack(Int);
			Bool			 RemoveAllTracks();

			Int			 GetSelectedIndex() const;
			Void			 SetSelectedIndex(Int);
			const BoCA::Track	&GetSelectedTrack() const;

			Bool			 AddTracksByFileNames(const Array<String> &);
			Void			 AddTracksByPattern(const String &, const String &, Bool);

			Bool			 LoadFromPlaylist(const String &);
			Bool			 SaveToPlaylist(const String &) const;

			Void			 SelectAll();
			Void			 SelectNone();
			Void			 ToggleSelection();

			Void			 StartJobRemoveAllTracks();
		slots:
			Void			 OnComponentSelectTrack(const BoCA::Track &);
			Void			 OnComponentMarkTrack(const BoCA::Track &);
			Void			 OnComponentUnmarkTrack(const BoCA::Track &);
	};
};

#endif
