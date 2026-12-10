#include "android_joblist.h"
#include "host_callbacks.h"

#include <config.h>
#include <utilities.h>
#include <smooth/io/drivers/driver_fd.h>

#include <jobs/joblist/addfiles.h>
#include <jobs/joblist/addfolders.h>
#include <jobs/joblist/removeall.h>

using namespace BoCA;
using namespace BoCA::AS;

freac::AndroidJobList *freac::AndroidJobList::instance = NIL;

freac::AndroidJobList::AndroidJobList()
{
	selectedIndex = -1;

	tracks.EnableLocking();

	BoCA::JobList	*joblist = BoCA::JobList::Get();

	joblist->onComponentAddTrack.Connect(&AndroidJobList::AddTrack, this);
	joblist->onComponentRemoveTrack.Connect(&AndroidJobList::RemoveTrack, this);
	joblist->onComponentModifyTrack.Connect(&AndroidJobList::UpdateTrackInfo, this);
	joblist->onComponentSelectTrack.Connect(&AndroidJobList::OnComponentSelectTrack, this);

	joblist->onComponentMarkTrack.Connect(&AndroidJobList::OnComponentMarkTrack, this);
	joblist->onComponentUnmarkTrack.Connect(&AndroidJobList::OnComponentUnmarkTrack, this);

	joblist->doAddFiles.Connect(&AndroidJobList::AddTracksByFileNames, this);
	joblist->doRemoveAllTracks.Connect(&AndroidJobList::RemoveAllTracks, this);
	joblist->getTrackList.Connect(&AndroidJobList::GetTrackList, this);
}

freac::AndroidJobList::~AndroidJobList()
{
	BoCA::JobList	*joblist = BoCA::JobList::Get();

	joblist->onComponentAddTrack.Disconnect(&AndroidJobList::AddTrack, this);
	joblist->onComponentRemoveTrack.Disconnect(&AndroidJobList::RemoveTrack, this);
	joblist->onComponentModifyTrack.Disconnect(&AndroidJobList::UpdateTrackInfo, this);
	joblist->onComponentSelectTrack.Disconnect(&AndroidJobList::OnComponentSelectTrack, this);

	joblist->onComponentMarkTrack.Disconnect(&AndroidJobList::OnComponentMarkTrack, this);
	joblist->onComponentUnmarkTrack.Disconnect(&AndroidJobList::OnComponentUnmarkTrack, this);

	joblist->doAddFiles.Disconnect(&AndroidJobList::AddTracksByFileNames, this);
	joblist->doRemoveAllTracks.Disconnect(&AndroidJobList::RemoveAllTracks, this);
	joblist->getTrackList.Disconnect(&AndroidJobList::GetTrackList, this);
}

freac::AndroidJobList *freac::AndroidJobList::Get()
{
	if (instance == NIL) instance = new AndroidJobList();

	return instance;
}

Void freac::AndroidJobList::Free()
{
	if (instance != NIL)
	{
		delete instance;

		instance = NIL;
	}
}

Int freac::AndroidJobList::FindTrackIndex(const Track &track) const
{
	for (Int i = 0; i < tracks.Length(); i++)
	{
		if (tracks.GetNth(i).GetTrackID() == track.GetTrackID()) return i;
	}

	return -1;
}

Int freac::AndroidJobList::GetNOfTracks() const
{
	return tracks.Length();
}

const BoCA::Track &freac::AndroidJobList::GetNthTrack(Int n) const
{
	static Track	 nil(NIL);

	if (n < 0 || tracks.Length() <= n) return nil;

	return tracks.GetNth(n);
}

Bool freac::AndroidJobList::IsNthTrackMarked(Int n) const
{
	if (n < 0 || marked.Length() <= n) return False;

	return marked.GetNth(n);
}

Void freac::AndroidJobList::SetNthTrackMarked(Int n, Bool mark)
{
	Track	 trackCopy;
	Bool	 changed = False;

	{
		Threads::Lock	 lock(mutex);

		if (n >= 0 && n < marked.Length() && marked.GetNth(n) != mark)
		{
			marked.SetNth(n, mark);

			trackCopy = tracks.GetNth(n);
			changed   = True;
		}
	}

	if (changed)
	{
		if (mark) BoCA::JobList::Get()->onApplicationMarkTrack.Emit(trackCopy);
		else	  BoCA::JobList::Get()->onApplicationUnmarkTrack.Emit(trackCopy);
	}
}

const Array<BoCA::Track> *freac::AndroidJobList::GetTrackList()
{
	return &tracks;
}

Array<BoCA::Track> freac::AndroidJobList::GetMarkedTracks()
{
	Threads::Lock		 lock(mutex);
	Array<BoCA::Track>	 result;

	for (Int i = 0; i < tracks.Length(); i++)
	{
		if (i < marked.Length() && marked.GetNth(i)) result.Add(tracks.GetNth(i));
	}

	return result;
}

Bool freac::AndroidJobList::AddTrack(const Track &iTrack)
{
	Track	 track = iTrack;

	track.SetOriginalInfo(track.GetInfo());

	{
		Threads::Lock	 lock(mutex);

		tracks.Add(track, track.GetTrackID());
		marked.Add(True, track.GetTrackID());
	}

	BoCA::JobList::Get()->onApplicationAddTrack.Emit(track);

	return True;
}

Bool freac::AndroidJobList::RemoveTrack(const Track &track)
{
	Int	 index = -1;

	{
		Threads::Lock	 lock(mutex);

		index = FindTrackIndex(track);
	}

	if (index >= 0)
	{
		BoCA::JobList::Get()->onApplicationRemoveTrack.Emit(track);

		Threads::Lock	 lock(mutex);

		index = FindTrackIndex(track);

		if (index >= 0)
		{
			tracks.RemoveNth(index);
			marked.RemoveNth(index);

			if (selectedIndex >= tracks.Length()) selectedIndex = tracks.Length() - 1;
		}
	}

	return True;
}

Bool freac::AndroidJobList::RemoveNthTrack(Int n)
{
	Track	 track;

	{
		Threads::Lock	 lock(mutex);

		if (n < 0 || n >= tracks.Length()) return False;

		track = tracks.GetNth(n);
	}

	return RemoveTrack(track);
}

Bool freac::AndroidJobList::RemoveAllTracks()
{
	BoCA::JobList::Get()->onApplicationRemoveAllTracks.Emit();

	{
		Threads::Lock	 lock(mutex);

		tracks.RemoveAll();
		marked.RemoveAll();

		selectedIndex = -1;
	}

	return True;
}

Int freac::AndroidJobList::GetSelectedIndex() const
{
	return selectedIndex;
}

Void freac::AndroidJobList::SetSelectedIndex(Int n)
{
	Track	 trackCopy;
	Bool	 valid = False;

	{
		Threads::Lock	 lock(mutex);

		if (n >= 0 && n < tracks.Length())
		{
			selectedIndex = n;
			trackCopy     = tracks.GetNth(n);
			valid	      = True;
		}
		else
		{
			selectedIndex = -1;
		}
	}

	if (valid) BoCA::JobList::Get()->onApplicationSelectTrack.Emit(trackCopy);
}

const BoCA::Track &freac::AndroidJobList::GetSelectedTrack() const
{
	return GetNthTrack(selectedIndex);
}

Bool freac::AndroidJobList::AddTracksByFileNames(const Array<String> &files)
{
	Array<String>	 filesToAdd;
	Array<String>	 foldersToAdd;

	foreach (const String &file, files)
	{
		if (LoadFromPlaylist(file)) continue;

		BoCA::I18n	*i18n = BoCA::I18n::Get();

		/* fd://<num> URIs come from SAF content providers via JNI and may refer to pipes
		 * that are not seekable; accept them unconditionally and let the decoder probe.
		 */
		if	(S::IO::DriverFD::IsFDURI(file)) filesToAdd.Add(file);
		else if (File(file).Exists())	   filesToAdd.Add(file);
		else if (Directory(file).Exists()) foldersToAdd.Add(file);
		else				   BoCA::Utilities::ErrorMessage("Unable to open file: %1\n\nError: %2", File(file).GetFileName(), i18n->TranslateString("File not found", "Errors"));
	}

	if (filesToAdd.Length()	  > 0) (new JobAddFiles(filesToAdd))->Schedule();
	if (foldersToAdd.Length() > 0) (new JobAddFolders(foldersToAdd))->Schedule();

	return True;
}

Void freac::AndroidJobList::AddTracksByPattern(const String &directory, const String &pattern, Bool searchSubDirectories)
{
	Array<String>	 jobFiles;

	FindTracksByPattern(jobFiles, directory, pattern, searchSubDirectories);

	if (jobFiles.Length() == 0)
	{
		BoCA::I18n	*i18n = BoCA::I18n::Get();

		i18n->SetContext("Joblist::Errors");

		BoCA::Utilities::ErrorMessage(i18n->TranslateString("No files found matching pattern: %1").Replace("%1", pattern));

		return;
	}

	AddTracksByFileNames(jobFiles);
}

Void freac::AndroidJobList::FindTracksByPattern(Array<String> &jobFiles, const String &directory, const String &pattern, Bool searchSubDirectories) const
{
	Directory	 dir(directory);

	if (searchSubDirectories)
	{
		const Array<Directory>	&directories = dir.GetDirectories();

		foreach (const Directory &subDir, directories) FindTracksByPattern(jobFiles, subDir, pattern, True);
	}

	if (pattern.Contains(Directory::GetDirectoryDelimiter()))
	{
		String	 head = pattern.Head(pattern.Find(Directory::GetDirectoryDelimiter()));
		String	 tail = pattern.Tail(pattern.Length() - pattern.Find(Directory::GetDirectoryDelimiter()) - 1);

		const Array<Directory>	&directories = dir.GetDirectoriesByPattern(head);

		foreach (const Directory &subDir, directories) FindTracksByPattern(jobFiles, subDir, tail, False);
	}
	else
	{
		const Array<File>	&files = dir.GetFilesByPattern(pattern);

		foreach (const File &file, files) jobFiles.Add(file);
	}
}

Void freac::AndroidJobList::UpdateTrackInfo(const Track &track)
{
	{
		Threads::Lock	 lock(mutex);

		Int	 index = FindTrackIndex(track);

		if (index >= 0) tracks.SetNth(index, track);
	}

	BoCA::JobList::Get()->onApplicationModifyTrack.Emit(track);
}

Bool freac::AndroidJobList::LoadFromPlaylist(const String &file)
{
	Registry		&boca	  = Registry::Get();
	PlaylistComponent	*playlist = NIL;

	for (Int i = 0; i < boca.GetNumberOfComponents(); i++)
	{
		if (boca.GetComponentType(i) != BoCA::COMPONENT_TYPE_PLAYLIST) continue;

		playlist = (PlaylistComponent *) boca.CreateComponentByID(boca.GetComponentID(i));

		if (playlist != NIL)
		{
			if (playlist->CanOpenFile(file)) break;

			boca.DeleteComponent(playlist);

			playlist = NIL;
		}
	}

	if (playlist == NIL) return False;

	const Array<Track>	&playlistTracks = playlist->ReadPlaylist(file);
	Array<String>		 files;

	foreach (const Track &track, playlistTracks) files.Add(track.fileName);

	if (files.Length() > 0) (new JobAddFiles(files))->Schedule();

	boca.DeleteComponent(playlist);

	return True;
}

Bool freac::AndroidJobList::SaveToPlaylist(const String &file) const
{
	Registry		&boca	  = Registry::Get();
	PlaylistComponent	*playlist = NIL;

	for (Int i = 0; i < boca.GetNumberOfComponents(); i++)
	{
		if (boca.GetComponentType(i) != BoCA::COMPONENT_TYPE_PLAYLIST) continue;

		playlist = (PlaylistComponent *) boca.CreateComponentByID(boca.GetComponentID(i));

		const Array<FileFormat *>	&formats = boca.GetComponentFormats(i);
		Bool				 found   = False;

		foreach (FileFormat *format, formats)
		{
			const Array<String>	&formatExtensions = format->GetExtensions();

			foreach (const String &formatExtension, formatExtensions)
			{
				if (!file.ToLower().EndsWith(String(".").Append(formatExtension.ToLower()))) continue;

				found = True;

				break;
			}

			if (found) break;
		}

		if (found) break;

		boca.DeleteComponent(playlist);

		playlist = NIL;
	}

	if (playlist == NIL) return False;

	playlist->SetTrackList(tracks);
	playlist->WritePlaylist(file);

	boca.DeleteComponent(playlist);

	return True;
}

Void freac::AndroidJobList::SelectAll()
{
	for (Int i = 0; i < tracks.Length(); i++) SetNthTrackMarked(i, True);
}

Void freac::AndroidJobList::SelectNone()
{
	for (Int i = 0; i < tracks.Length(); i++) SetNthTrackMarked(i, False);
}

Void freac::AndroidJobList::ToggleSelection()
{
	for (Int i = 0; i < tracks.Length(); i++) SetNthTrackMarked(i, !IsNthTrackMarked(i));
}

Void freac::AndroidJobList::StartJobRemoveAllTracks()
{
	(new JobRemoveAllTracks())->Schedule();
}

Void freac::AndroidJobList::OnComponentSelectTrack(const Track &track)
{
	Int	 index = FindTrackIndex(track);

	if (index >= 0) selectedIndex = index;
}

Void freac::AndroidJobList::OnComponentMarkTrack(const Track &track)
{
	Int	 index = FindTrackIndex(track);

	if (index >= 0) SetNthTrackMarked(index, True);
}

Void freac::AndroidJobList::OnComponentUnmarkTrack(const Track &track)
{
	Int	 index = FindTrackIndex(track);

	if (index >= 0) SetNthTrackMarked(index, False);
}
