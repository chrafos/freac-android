 /* The smooth Class Library
  * Copyright (C) 1998-2026 Robert Kausch <robert.kausch@gmx.net>
  *
  * This library is free software; you can redistribute it and/or
  * modify it under the terms of "The Artistic License, Version 2.0".
  *
  * THIS PACKAGE IS PROVIDED "AS IS" AND WITHOUT ANY EXPRESS OR
  * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
  * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE. */

/* Minimal headless GUI/Application + stub layer for Android / SMOOTH_HEADLESS builds.
 * Provides all smooth::GUI symbols referenced by smooth core, BoCA, and fre:ac engine
 * without linking X11, Wayland, GTK3, Cairo, or widget toolkits.
 */

#include <smooth/gui/application/application.h>
#include <smooth/gui/dialogs/messagebox.h>
#include <smooth/gui/widgets/layer.h>
#include <smooth/gui/widgets/multi/generic/container.h>
#include <smooth/gui/widgets/multi/generic/entry.h>
#include <smooth/gui/widgets/multi/list/list.h>
#include <smooth/gui/widgets/multi/list/combobox.h>
#include <smooth/gui/widgets/multi/list/listentry.h>
#include <smooth/gui/widgets/basic/groupbox.h>
#include <smooth/gui/widgets/basic/text.h>
#include <smooth/gui/widgets/basic/checkbox.h>
#include <smooth/gui/widgets/basic/editbox.h>
#include <smooth/gui/widgets/basic/slider.h>
#include <smooth/graphics/forms/rect.h>
#include <smooth/system/event.h>
#include <smooth/system/screen.h>
#include <smooth/threads/thread.h>
#include <smooth/threads/mutex.h>
#include <smooth/templates/threadlocal.h>
#include <smooth/files/directory.h>
#include <smooth/files/file.h>
#include <smooth/foreach.h>
#include <smooth/init.h>

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <limits.h>

#ifndef PATH_MAX
#	define PATH_MAX 4096
#endif

/* Minimal Widget base symbols needed by Application (and any BoCA/core subclasses)
 */
const S::Short	 S::GUI::Widget::classID = S::Object::RequestClassID();

S::GUI::Widget::Widget(const Point &iPos, const Size &iSize)
{
	type		 = classID;
	registered	 = False;
	container	 = NIL;
	visible		 = True;
	active		 = True;
	focussed	 = False;
	subtype		 = 0;
	pos		 = iPos;
	size		 = iSize;
	realPosValid	 = False;
	realSizeValid	 = False;
	orientation	 = OR_UPPERLEFT;
	text		 = NIL;
	unscaledTextSize = Size();
	scaledTextSize	 = Size();
	mouseOver	 = False;
	leftButtonDown	 = False;
	rightButtonDown	 = False;
	alwaysActive	 = False;
	backgroundColorSet = False;
	tooltip		 = NIL;
	tipTimer	 = NIL;
	font		 = Font();
}

S::GUI::Widget::~Widget() { }
S::Int S::GUI::Widget::EnableLocking(Bool enable) { return Object::EnableLocking(enable); }
S::Int S::GUI::Widget::Paint(Int) { return Success(); }
S::Int S::GUI::Widget::Process(Int, Int, Int) { return MessageUnknown; }
S::Int S::GUI::Widget::Show() { visible = True; return Success(); }
S::Int S::GUI::Widget::Hide() { visible = False; return Success(); }
S::Int S::GUI::Widget::Activate() { active = True; return Success(); }
S::Int S::GUI::Widget::Deactivate() { active = False; return Success(); }
S::Int S::GUI::Widget::SetMetrics(const Point &nPos, const Size &nSize) { pos = nPos; size = nSize; return Success(); }
S::Int S::GUI::Widget::SetText(const String &nText) { text = nText; return Success(); }
S::Int S::GUI::Widget::SetTooltipText(const String &nText) { tooltipText = nText; return Success(); }
S::Int S::GUI::Widget::SetTooltipLayer(Layer *nLayer) { tooltipLayer = nLayer; return Success(); }
S::Int S::GUI::Widget::SetFont(const Font &nFont) { font = nFont; return Success(); }
S::Int S::GUI::Widget::SetOrientation(Int nOrientation) { orientation = nOrientation; return Success(); }
S::Int S::GUI::Widget::SetBackgroundColor(const Color &nColor) { backgroundColor = nColor; backgroundColorSet = True; return Success(); }
const S::GUI::Color &S::GUI::Widget::GetBackgroundColor() const { return backgroundColor; }
S::Bool S::GUI::Widget::IsBackgroundColorSet() const { return backgroundColorSet; }
S::Bool S::GUI::Widget::IsDropTarget() const { return dropTarget; }
S::Bool S::GUI::Widget::IsAffected(const Rect &) const { return False; }
S::Bool S::GUI::Widget::IsRightToLeft() const { return False; }
S::Int S::GUI::Widget::SetFocus() { focussed = True; return Success(); }
S::GUI::Point S::GUI::Widget::GetRealPosition() const { return pos; }
S::GUI::Size S::GUI::Widget::GetRealSize() const { return size; }
S::GUI::Rect S::GUI::Widget::GetVisibleArea() const { return Rect(pos, size); }
S::GUI::Window *S::GUI::Widget::GetContainerWindow() const { return NIL; }
S::GUI::Surface *S::GUI::Widget::GetDrawSurface() const { return NIL; }
S::GUI::Widget *S::GUI::Widget::GetPreviousTabstopWidget(Int) const { return NIL; }
S::GUI::Widget *S::GUI::Widget::GetNextTabstopWidget(Int) const { return NIL; }
S::Int S::GUI::Widget::Add(Widget *) { return Success(); }
S::Int S::GUI::Widget::Remove(Widget *) { return Success(); }
S::Void S::GUI::Widget::ComputeTextSize() { }
S::Void S::GUI::Widget::InvalidateMetrics() { }
S::Void S::GUI::Widget::SetFocusByKeyboard() { }
S::Void S::GUI::Widget::ActivateTooltip() { }
S::Void S::GUI::Widget::DeactivateTooltip() { }
S::Void S::GUI::Widget::EnqueueForDeletion() { Object::EnqueueForDeletion(); }
S::Bool S::GUI::Widget::DefaultHitTest(const Point &) { return False; }
S::Void S::GUI::Widget::OpenContextMenu() { }
S::Void S::GUI::Widget::CloseContextMenu() { }

/* Minimal Layer / Entry / ListEntry stubs needed by BoCA::ConfigLayer and freac::Job
 */
const S::Short	 S::GUI::Layer::classID = S::Object::RequestClassID();

S::GUI::Layer::Layer(const String &name) : Widget(Point(0, 0), Size(0, 0))
{
	type = classID;
	text = name;
}

S::GUI::Layer::~Layer() { }
S::Int S::GUI::Layer::Paint(Int) { return Success(); }
S::Int S::GUI::Layer::SetMetrics(const Point &nPos, const Size &nSize) { return Widget::SetMetrics(nPos, nSize); }

const S::Short	 S::GUI::Entry::classID = S::Object::RequestClassID();

S::GUI::Entry::Entry() : Widget(Point(0, 0), Size(0, 0))
{
	type = classID;
}

S::GUI::Entry::~Entry() { }

const S::Short	 S::GUI::ListEntry::classID = S::Object::RequestClassID();
const S::String	 S::GUI::ListEntry::tabDelimiter = "\t";

S::GUI::ListEntry::ListEntry(const String &iText)
{
	type	    = classID;
	text	    = iText;
	marked	    = False;
	selected    = False;
	hotspot	    = NIL;
	markHotspot = NIL;
}

S::GUI::ListEntry::~ListEntry() { }
S::Int S::GUI::ListEntry::Paint(Int) { return Success(); }
S::Bool S::GUI::ListEntry::IsTypeCompatible(Short compType) const { return (compType == classID || compType == Entry::classID || compType == Widget::classID); }
S::Int S::GUI::ListEntry::SetMark(Bool nMarked) { marked = nMarked; return Success(); }
S::Int S::GUI::ListEntry::Select() { selected = True; return Success(); }
S::Int S::GUI::ListEntry::Deselect() { selected = False; return Success(); }
S::String S::GUI::ListEntry::GetNthTabText(Int) const { return text; }

/* Application symbols
 */
const S::Short		 S::GUI::Application::classID = S::Object::RequestClassID();

S::String		 S::GUI::Application::command;
S::Array<S::String>	 S::GUI::Application::args;

S::String		 S::GUI::Application::startupDirectory;
S::String		 S::GUI::Application::applicationDirectory;

S::Float		 S::GUI::Application::scaleFactor = 1.0;

S::GUI::Application::Application(const String &name) : Widget(Point(0, 0), Size(0, 0))
{
	type = classID;
	text = (name == NIL ? String("fre:ac") : name);
}

S::GUI::Application::~Application()
{
}

S::Int S::GUI::Application::Loop()
{
	return Success();
}

S::Void S::GUI::Application::SetArguments(const Array<String> &nArgs)
{
	args.RemoveAll();

	foreach (const String &arg, nArgs)
	{
		if (arg.StartsWith("--scale:")) { scaleFactor = arg.Tail(arg.Length() - 8).ToFloat(); continue; }

		args.Add(arg);
	}
}

S::String S::GUI::Application::GetStartupDirectory()
{
	if (startupDirectory != NIL)
	{
		if (!startupDirectory.EndsWith("/")) startupDirectory.Append("/");

		return startupDirectory;
	}

	Buffer<char>	 buffer(PATH_MAX + 1);

	if (getcwd(buffer, buffer.Size()) != NIL) startupDirectory = buffer;

	if (startupDirectory == NIL) startupDirectory = "/";
	if (!startupDirectory.EndsWith("/")) startupDirectory.Append("/");

	return startupDirectory;
}

S::String S::GUI::Application::GetApplicationDirectory()
{
	if (applicationDirectory != NIL)
	{
		if (!applicationDirectory.EndsWith("/")) applicationDirectory.Append("/");

		return applicationDirectory;
	}

	Buffer<char>	 buffer(PATH_MAX + 1);

	buffer.Zero();

	if (readlink(String("/proc/").Append(String::FromInt(getpid())).Append("/exe"), buffer, buffer.Size() - 1) > 0)
	{
		applicationDirectory = buffer;
		applicationDirectory[applicationDirectory.FindLast(Directory::GetDirectoryDelimiter()) + 1] = 0;
	}

	if (applicationDirectory == NIL) applicationDirectory = GetStartupDirectory();

	return applicationDirectory;
}

namespace smooth
{
	static Threads::Mutex		*appLockMutex = NIL;

	static UnsignedInt32		 appLockOwner = UnsignedInt32(-1);
	static multithread (intptr_t)	 appLockCount = 0;
};

S::Int	 addApplicationInitTmp = S::AddInitFunction(&S::GUI::Application::Lock::Initialize);
S::Int	 addApplicationFreeTmp = S::AddFreeFunction(&S::GUI::Application::Lock::Free);

S::Int S::GUI::Application::Lock::Initialize()
{
	appLockMutex = new Threads::Mutex();

	return Success();
}

S::Int S::GUI::Application::Lock::Free()
{
	delete appLockMutex;

	appLockMutex = NIL;

	return Success();
}

S::Bool S::GUI::Application::Lock::Acquire()
{
	if (appLockMutex == NIL || !appLockMutex->Lock()) return False;

	if (!appLockCount++) appLockOwner = Threads::Thread::GetCurrentThreadID();

	return True;
}

S::Bool S::GUI::Application::Lock::Release()
{
	if (appLockMutex == NIL || !appLockCount) return False;

	if (!--appLockCount) appLockOwner = UnsignedInt32(-1);

	return appLockMutex->Release();
}

S::Int S::GUI::Application::Lock::SuspendLock()
{
	if (GetOwnerThreadID() != Threads::Thread::GetCurrentThreadID()) return 0;

	Int	 suspendCount = appLockCount;

	for (Int i = 0; i < suspendCount; i++) Release();

	return suspendCount;
}

S::Bool S::GUI::Application::Lock::ResumeLock(Int resumeCount)
{
	if (resumeCount == 0) return False;

	for (Int i = 0; i < resumeCount; i++) Acquire();

	return True;
}

S::UnsignedInt32 S::GUI::Application::Lock::GetOwnerThreadID()
{
	return appLockOwner;
}

/* Headless QuickMessage stubs (routed to stderr / Android logcat by JNI layer if needed)
 */
S::Int S::GUI::Dialogs::QuickMessage(const String &text, const String &title, Int buttons, const Bitmap &)
{
	fprintf(stderr, "[smooth][%s] %s\n", (const char *) title.ConvertTo("UTF-8"), (const char *) text.ConvertTo("UTF-8"));

	return Message::Button::Ok;
}

S::Int S::GUI::Dialogs::QuickMessage(const String &text, const String &title, Int buttons, Int)
{
	fprintf(stderr, "[smooth][%s] %s\n", (const char *) title.ConvertTo("UTF-8"), (const char *) text.ConvertTo("UTF-8"));

	return Message::Button::Ok;
}

/* Headless Container / widget stubs required by BoCA configuration layers.
 * These never render: all geometry and state changes are accepted and ignored.
 */
const S::Short	 S::GUI::Container::classID = S::Object::RequestClassID();

S::GUI::Container::Container() : Widget(Point(0, 0), Size(0, 0))
{
	type = classID;
}

S::GUI::Container::~Container() { }
S::Int S::GUI::Container::EnableLocking(Bool enable) { return Widget::EnableLocking(enable); }
S::Int S::GUI::Container::Add(Widget *) { return Success(); }
S::Int S::GUI::Container::Remove(Widget *) { return Success(); }
S::Int S::GUI::Container::RemoveAllEntries() { elementOrder.RemoveAll(); createdEntry.RemoveAll(); return Success(); }
S::Int S::GUI::Container::MoveEntry(Int, Int) { return Success(); }

const S::Short	 S::GUI::GroupBox::classID = S::Object::RequestClassID();

S::GUI::GroupBox::GroupBox(const String &iText, const Point &iPos, const Size &iSize) : Layer(iText)
{
	type = classID;

	Widget::SetMetrics(iPos, iSize);
}

S::GUI::GroupBox::~GroupBox() { }
S::Int S::GUI::GroupBox::Paint(Int) { return Success(); }
S::Int S::GUI::GroupBox::Activate() { return Layer::Activate(); }
S::Int S::GUI::GroupBox::Deactivate() { return Layer::Deactivate(); }
S::Int S::GUI::GroupBox::Show() { return Layer::Show(); }
S::Int S::GUI::GroupBox::Hide() { return Layer::Hide(); }

const S::Short	 S::GUI::Text::classID = S::Object::RequestClassID();

S::GUI::Text::Text(const String &iText, const Point &iPos, const Size &iSize) : Widget(iPos, iSize)
{
	type = classID;
	text = iText;
}

S::GUI::Text::~Text() { }
S::Int S::GUI::Text::Paint(Int) { return Success(); }
S::Int S::GUI::Text::SetText(const String &nText) { text = nText; return Success(); }
S::Int S::GUI::Text::SetFont(const Font &nFont) { font = nFont; return Success(); }

const S::Short	 S::GUI::CheckBox::classID = S::Object::RequestClassID();
S::Signal0<S::Void> S::GUI::CheckBox::internalCheckValues;

S::GUI::CheckBox::CheckBox(const String &iText, const Point &iPos, const Size &iSize, Bool *iVariable) : Widget(iPos, iSize)
{
	type	  = classID;
	text	  = iText;
	dummyVariable = False;
	variable  = (iVariable == NIL ? &dummyVariable : iVariable);
	state	  = *variable;
	hotspot	  = NIL;
}

S::GUI::CheckBox::~CheckBox() { }
S::Int S::GUI::CheckBox::Paint(Int) { return Success(); }
S::Int S::GUI::CheckBox::SetChecked(Bool checked) { *variable = checked; state = checked; return Success(); }
S::Void S::GUI::CheckBox::InternalCheckValues() { state = *variable; }
S::Void S::GUI::CheckBox::OnLeftButtonClick() { SetChecked(!*variable); }

const S::Short	 S::GUI::EditBox::classID = S::Object::RequestClassID();

S::GUI::EditBox::EditBox(const Point &iPos, const Size &iSize, Int) : Widget(iPos, iSize)
{
	type	   = classID;
	cursor	   = NIL;
	dropDownList = NIL;
	comboBox   = NIL;
}

S::GUI::EditBox::EditBox(const String &iText, const Point &iPos, const Size &iSize, Int) : Widget(iPos, iSize)
{
	type	   = classID;
	text	   = iText;
	cursor	   = NIL;
	dropDownList = NIL;
	comboBox   = NIL;
}

S::GUI::EditBox::~EditBox() { }
S::Int S::GUI::EditBox::Paint(Int) { return Success(); }
S::Int S::GUI::EditBox::SetDropDownList(List *) { return Success(); }
S::Void S::GUI::EditBox::OnSelectEntry(ListEntry *) { }
S::Void S::GUI::EditBox::OnChangeSize(const Size &) { }

const S::Short	 S::GUI::Slider::classID = S::Object::RequestClassID();

S::GUI::Slider::Slider(const Point &iPos, const Size &iSize, Int iStartValue, Int *iVariable, Int iEndValue, Int) : Widget(iPos, iSize)
{
	type	  = classID;
	dummyVariable = iStartValue;
	previousValue = iStartValue;
	mouseBias = 0;
	dragging  = False;
	gripSize  = 0;
	variable  = (iVariable == NIL ? &dummyVariable : iVariable);
	startValue = iStartValue;
	endValue  = iEndValue;
	clickHotspot = NIL;
	dragHotspot  = NIL;
}

S::GUI::Slider::~Slider() { }
S::Int S::GUI::Slider::Paint(Int) { return Success(); }
S::Int S::GUI::Slider::SetRange(Int nStart, Int nEnd) { startValue = nStart; endValue = nEnd; return Success(); }
S::Void S::GUI::Slider::SetValue(Int nValue) { *variable = nValue; previousValue = nValue; }
S::Int S::GUI::Slider::SetGripSize(Int nSize) { gripSize = nSize; return Success(); }
S::Void S::GUI::Slider::UpdateHotspotPositions() { }
S::Void S::GUI::Slider::OnMouseClick(const Point &) { }
S::Void S::GUI::Slider::OnMouseDragStart(const Point &) { }
S::Void S::GUI::Slider::OnMouseDrag(const Point &) { }
S::Void S::GUI::Slider::OnMouseDragEnd(const Point &) { }

const S::Short	 S::GUI::List::classID = S::Object::RequestClassID();

S::GUI::List::List() : Container()
{
	type = classID;
}

S::GUI::List::~List() { }

S::GUI::ListEntry *S::GUI::List::AddEntry(const String &iText, Bool)
{
	ListEntry	*entry = new ListEntry(iText);

	Container::Add(entry);

	return entry;
}

S::GUI::ListEntry *S::GUI::List::AddSeparator()
{
	return AddEntry("- ");
}

S::Int S::GUI::List::Add(Widget *widget) { return Container::Add(widget); }
S::GUI::ListEntry *S::GUI::List::GetSelectedEntry() const { return NIL; }
S::GUI::ListEntry *S::GUI::List::GetEntry(const String &) const { return NIL; }
S::Int S::GUI::List::GetSelectedEntryNumber() const { return -1; }
S::Int S::GUI::List::GetEntryNumber(const String &) const { return -1; }
S::Int S::GUI::List::SelectEntry(const ListEntry *entry) { return (entry == NIL ? Error() : Success()); }
S::Int S::GUI::List::SelectEntry(const String &) { return Success(); }
S::Int S::GUI::List::SelectNthEntry(Int) { return Success(); }

const S::Short	 S::GUI::ComboBox::classID = S::Object::RequestClassID();

S::GUI::ComboBox::ComboBox(const Point &iPos, const Size &iSize) : List()
{
	type		 = classID;
	toolWindow	 = NIL;
	listBox		 = NIL;
	listBoxClosed	 = 0;
	prevSelectedEntry = -1;
	hotspot		 = NIL;
	buttonHotspot	 = NIL;

	Widget::SetMetrics(iPos, iSize);
}

S::GUI::ComboBox::~ComboBox() { }
S::Int S::GUI::ComboBox::Paint(Int) { return Success(); }
S::Void S::GUI::ComboBox::OpenListBox() { }
S::Void S::GUI::ComboBox::CloseListBox() { }
S::Void S::GUI::ComboBox::OnSelectEntry(ListEntry *) { }
S::Void S::GUI::ComboBox::OnChangeSize(const Size &) { }
