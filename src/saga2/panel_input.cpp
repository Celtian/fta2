/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * aint32 with this program; if not, write to the Free Software
 *
 *
 * Based on the original sources
 *   Faery Tale II -- The Halls of the Dead
 *   (c) 1993-1996 The Wyrmkeep Entertainment Co.
 */

#include "platform/runtime.h"

#include "saga2/saga2.h"
#include "saga2/panel.h"
#include "saga2/detection.h"
#include "saga2/fontlib.h"
#include "saga2/floating.h"
#include "saga2/display.h"
#include "saga2/gbevel.h"
#include "saga2/document.h"
#include "saga2/contain.h"

namespace Saga2 {
extern int lockUINest;
void gToolBase::setActive(gPanel *ctl) {
	if (_activePanel && _activePanel == ctl)
		return;
	if (_activePanel)
		_activePanel->deactivate();
	if (ctl == nullptr || ctl->activate(kEventNone))
		_activePanel = ctl;
}

static ContainerView *findWheelView(const Native::Event &event, Native::List<gWindow *> &windows) {
	ContainerView *wheelView = nullptr;
	const Point16 position(event.mouse.x, event.mouse.y);
	bool covered = ModalWindow::_current != nullptr;
	for (auto *window : windows) {
		const Rect16 box = window->getExtent();
		const Point16 local(event.mouse.x - box.x, event.mouse.y - box.y);
		const bool under = !covered && box.ptInside(position);
		if (auto *container = dynamic_cast<ContainerWindow *>(window)) {
			auto &view = container->getView();
			if (under && view.supportsGridScrolling() && view.getExtent().ptInside(local))
				wheelView = &view;
			else
				view._wheelRemainder = 0;
		}
		if (box.ptInside(position))
			covered = true;
	}
	return wheelView;
}

void gToolBase::handleDocumentWheel(const Native::Event &event) {
	auto *document = dynamic_cast<CDocument *>(topWindow());
	if (!document || ModalWindow::_current != document)
		return;
	const Rect16 box = document->getExtent();
	document->handleWheel(Point16(event.mouse.x - box.x, event.mouse.y - box.y), event.wheelY);
}
bool gToolBase::isSpellWheelDrag(ContainerView *view) const {
	return _activePanel == view && view->isSpellDragging() && _curMouseState.left &&
		   !_curMouseState.right && !_rightDrag;
}
bool gToolBase::canScrollWheelView(ContainerView *view) const {
	if (!view)
		return false;
	const bool released =
		!_curMouseState.left && !_curMouseState.right && !_leftDrag && !_rightDrag;
	if (!isSpellWheelDrag(view) && !released)
		return false;
	return !g_vm->_cnm->_objToGet;
}
void gToolBase::handleWheel(const Native::Event &event, ContainerView *wheelView) {
	if (lockUINest != 0)
		return;
	handleDocumentWheel(event);
	if (!canScrollWheelView(wheelView))
		return;
	const auto box = wheelView->_window.getExtent();
	const auto grid = wheelView->getExtent();
	wheelView->handleWheel(Point16(event.mouse.x - box.x - grid.x, event.mouse.y - box.y - grid.y),
						   event.wheelY);
}

void gToolBase::pressMousePanel() {
	if (!_mousePanel)
		return;
	// if over a control
	setMsgQ(_msg, _mousePanel); // set up gPanelMessage
	//				_msg._pickPos.x = _pickPos.x - _mousePanel->extent.x;
	//				_msg._pickPos.y = _pickPos.y - _mousePanel->extent.y;
	_msg._inPanel = 1;

	if (_activeWindow && _activeWindow->isModal()) {
		_mouseWindow = _activeWindow;
	} else if (_mouseWindow == nullptr) {
		_mouseWindow = &_mousePanel->_window;
	}

	if (_mouseWindow && _mouseWindow != _activeWindow) {
		_msg._pickAbsPos = _pickPos;
		//  Re-order the windows.
		_mouseWindow->toFront();
	}
	// send it a hit message
	if (_mousePanel->pointerHit(_msg)) {
		_activePanel = _mousePanel;
		if (_curMouseState.left)
			_leftDrag = true;
		else
			_rightDrag = true;
	}
}

void gToolBase::recordMouseClick(int32 &lastClickTime, Point16 &lastClickPos) {
	//  Check for mouse double-click. Check to see that
	//  the elapsed time from the last click is less than
	//  1/3 of a second, and that the mouse ptr hasn't moved
	//  very much.

	if (((uint32)(_msg._timeStamp - lastClickTime) < 333) || _curMouseState.left > 1 ||
		_curMouseState.right > 1) {
		Point16 diff = lastClickPos - _curMouseState.pos;

		if (ABS(diff.x) + ABS(diff.y) < 6)
			_msg._doubleClick = 1;
	}

	//  Record the last mouse time and position for
	//  future double-click checks.

	lastClickTime = _msg._timeStamp;
	lastClickPos = _curMouseState.pos;
}

void gToolBase::releaseMousePanel() {
	if (_activePanel && _mousePanel) { // if a control is active
		setMsg(_msg, _mousePanel);	   // send it a release message
		_mousePanel->pointerRelease(_msg);
	}
	_leftDrag = _rightDrag = false;
}

void gToolBase::dispatchMouseButtons(const gMouseState &prevState, int32 &lastClickTime,
									 Point16 &lastClickPos) {
	if (prevState.left == _curMouseState.left && prevState.right == _curMouseState.right)
		return;

	//  If both buttons were previously up, then a mouse
	//  hit must have occurred.

	if (prevState.left == 0 && prevState.right == 0) {

		recordMouseClick(lastClickTime, lastClickPos);

		pressMousePanel();
	} else if ((_leftDrag && _curMouseState.left == false) // check for release
			   || (_rightDrag && _curMouseState.right == false)) {
		releaseMousePanel();
	}
}

void gToolBase::notifyMouseLeave(gWindow *w, gPanel *pickPanel) {
	if (!_mousePanel || _mousePanel == pickPanel)
		return;
	if (&_mousePanel->_window != w) {
		//  Temporarily adjust _pickPos to be relative to the old panel's window
		//  instead of the new panel's window.
		_pickPos.x = _curMouseState.pos.x - _mousePanel->_window._extent.x;
		_pickPos.y = _curMouseState.pos.y - _mousePanel->_window._extent.y;

		setMsgQ(_msg, _mousePanel); // set up gPanelMessage

		_pickPos.x = _curMouseState.pos.x - w->_extent.x;
		_pickPos.y = _curMouseState.pos.y - w->_extent.y;
	} else {
		setMsgQ(_msg, _mousePanel); // set up gPanelMessage
	}
	//			_msg._pickPos.x  = _pickPos.x - _mousePanel->extent.x;
	//			_msg._pickPos.y  = _pickPos.y - _mousePanel->extent.y;
	_msg._inPanel = 0;
	_msg._pointerEnter = 0;
	_msg._pointerLeave = 1;

	_mousePanel->pointerMove(_msg);
}

bool gToolBase::updateMousePanel() {
	gWindow *w;
	gPanel *ctl, *pickPanel = nullptr;
	//  If the point is within the window
	Native::List<gWindow *>::iterator it;
	for (it = _windowList.begin(); it != _windowList.end(); ++it) {
		w = *it;
		if (w->_extent.ptInside(_curMouseState.pos) || w->isModal()) {
			//  Set up the pick position relative to the window

			_pickPos.x = _curMouseState.pos.x - w->_extent.x;
			_pickPos.y = _curMouseState.pos.y - w->_extent.y;

			if ((ctl = w->hitTest(_pickPos)) != nullptr)
				pickPanel = ctl;
			else
				pickPanel = w;

			break;
		}
	}

	if (it == _windowList.end()) {
		return false;
	}

	_mouseWindow = w;

	//  If the mouse is not over the control any more, tell it so.

	notifyMouseLeave(w, pickPanel);

	//  If the mouse is over a new control, make that the current
	//  mouse control.

	if (pickPanel) {
		setMsg(_msg, pickPanel); // set up gPanelMessage
								 //			_msg._pickPos.x  = _pickPos.x - pickPanel->extent.x;
								 //			_msg._pickPos.y  = _pickPos.y - pickPanel->extent.y;
		_msg._leftButton = _curMouseState.left ? 1 : 0;
		//			_msg._inPanel        = pickPanel->extent.ptInside(_pickPos);
		_msg._pointerEnter = (_mousePanel == pickPanel) ? 0 : 1;
		_msg._pointerLeave = 0;

		_mousePanel = pickPanel;
		_mousePanel->pointerMove(_msg);
	} else
		_mousePanel = nullptr;
	return true;
}

void gToolBase::prepareMouseMessage(gWindow *w, uint32 time) {
	//  Set up the pick position relative to the window

	if (_activePanel) {
		_pickPos.x = _curMouseState.pos.x - _activePanel->_window._extent.x;
		_pickPos.y = _curMouseState.pos.y - _activePanel->_window._extent.y;
	} else {
		_pickPos.x = _curMouseState.pos.x - w->_extent.x;
		_pickPos.y = _curMouseState.pos.y - w->_extent.y;
	}

	//  Fill in the message to be sent to the various panels

	_msg._pickAbsPos = _pickPos;
	_msg._leftButton = _curMouseState.left ? 1 : 0;
	_msg._rightButton = _curMouseState.right ? 1 : 0;
	_msg._pointerEnter = 0;
	_msg._pointerLeave = 0;
	_msg._doubleClick = 0;
	_msg._timeStamp = time;

	if (((_curMouseState.left && !_leftDrag)	   // if left button hit
		 || (_curMouseState.right && !_rightDrag)) // or right button hit
		&& _activePanel != nullptr) {			   // and a panel is active
		//  Then we have a button hit event. If the button hit
		//  is occurring outside the panel, then it should be
		//  de_selected.

		if (_activePanel->_extent.ptInside(_pickPos) == false)
			_activePanel->deactivate();
	}
}

void gToolBase::deliverMouseMove(const gMouseState &prevState) {
	if (prevState.pos == _curMouseState.pos)
		;							// don't do anything if same pos
	else if (_activePanel) {		// if control active
		_mousePanel = _activePanel; // assume mouse over active panel

		if (_leftDrag || _rightDrag) {
			setMsg(_msg, _activePanel);		 // set up gPanelMessage
			_activePanel->pointerDrag(_msg); // send panel a mouse movement
		} else {
			setMsg(_msg, _activePanel);		 // set up gPanelMessage
			_activePanel->pointerMove(_msg); // send panel a mouse movement
		}
	}
}

void gToolBase::updateMouseState(const Native::Event &event) {
	switch (event.type) {
	case Native::EVENT_LBUTTONDOWN:
		_curMouseState.left = true;
		break;
	case Native::EVENT_RBUTTONDOWN:
		_curMouseState.right = true;
		break;
	case Native::EVENT_LBUTTONUP:
		_curMouseState.left = false;
		break;
	case Native::EVENT_RBUTTONUP:
		_curMouseState.right = false;
		break;
	case Native::EVENT_MOUSEMOVE:
		_curMouseState.pos.x = event.mouse.x;
		_curMouseState.pos.y = event.mouse.y;
		g_vm->_pointer->move(Point16(_curMouseState.pos.x, _curMouseState.pos.y));
		break;
	default:
		break;
	}
}

void gToolBase::handleMouse(Native::Event &event, uint32 time) {
	if (event.type == Native::EVENT_FOCUSLOST) {
		leavePanel();
		_curMouseState.left = _curMouseState.right = false;
		_leftDrag = _rightDrag = false;
		return;
	}
	// Resolve the frontmost window at the event position without changing focus.
	ContainerView *wheelView = nullptr;
	if (event.type == Native::EVENT_MOUSEWHEEL || event.type == Native::EVENT_MOUSEMOVE) {
		wheelView = findWheelView(event, _windowList);
	}
	if (event.type == Native::EVENT_MOUSEWHEEL) {
		handleWheel(event, wheelView);
		return;
	}
	gWindow *w = _activeWindow;
	static gMouseState prevState;
	static int32 lastClickTime = 0x8000;
	static Point16 lastClickPos;

	// Emulate mouse state for now
	updateMouseState(event);

	//  Do nothing if UI locked.
	if (lockUINest > 0)
		return;

	if (g_vm->getGameId() == GID_DINO && _curMouseState.right) {
		cycleCursor();
		return;
	}

	//  Code for "Tool tip delay"
	if (prevState.pos != _curMouseState.pos && prevState.left != _curMouseState.left &&
		prevState.right != _curMouseState.right) {
		_lastMouseMoveTime = _msg._timeStamp;
		if (_mouseHintSet)
			setMouseTextF(nullptr);
	}

	//  If there is no active window, then do nothing.

	if (w == nullptr) {
		prevState = _curMouseState;
		return;
	}

	prepareMouseMessage(w, time);

	deliverMouseMove(prevState);

	if (!_activePanel && !updateMousePanel()) {
		prevState = _curMouseState;
		return;
	}

	//  Fix up flags because earlier code may have changed them

	_msg._pointerEnter = 0;
	_msg._pointerLeave = 0;

	//  Send appropriate button-press messages to the panels

	dispatchMouseButtons(prevState, lastClickTime, lastClickPos);

	prevState = _curMouseState;
}

void gToolBase::leavePanel() {
	_msg._timeStamp = g_platform->getMillis();

	if (_mousePanel) {
		_msg._inPanel = 0;
		_msg._pointerEnter = 0;
		_msg._pointerLeave = 1;

		_mousePanel->pointerMove(_msg);
		_mousePanel = nullptr;
	}

	if (_activePanel)
		_activePanel->deactivate();
}

void gToolBase::cancelSpellDrag() {
	for (auto *window : _windowList)
		if (auto *container = dynamic_cast<ContainerWindow *>(window))
			container->getView().cancelSpellDrag();
}

} // namespace Saga2
