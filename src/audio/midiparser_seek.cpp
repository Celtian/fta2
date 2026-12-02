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
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "audio/midiparser.h"
#include "audio/midi.h"
#include "platform/runtime.h"
#include "platform/runtime.h"

void MidiParser::hangAllActiveNotes() {
	// Search for note off events until we have
	// accounted for every active note.
	uint16 tempActive[128];
	memcpy(tempActive, _activeNotes, sizeof(tempActive));
	Tracker currentPos(_position);

	while (true) {
		int i;
		for (i = 0; i < 128; ++i)
			if (tempActive[i] != 0)
				break;
		if (i == 128)
			break;

		if (_position.isTracking(_nextEvent->subtrack))
			parseNextEvent(_nextSubtrackEvents[_nextEvent->subtrack]);
		determineNextEvent();

		uint8 subtrack = _nextEvent->subtrack;
		uint32 eventTick = _position._subtracks[subtrack]._lastEventTick + _nextEvent->delta;
		if (_nextEvent->command() == 0x8) {
			if (tempActive[_nextEvent->basic.param1] & (1 << _nextEvent->channel())) {
				hangingNote(_nextEvent->channel(), _nextEvent->basic.param1,
							(eventTick - currentPos._lastEventTick) * _psecPerTick, false);
				tempActive[_nextEvent->basic.param1] &= ~(1 << _nextEvent->channel());
			}
		} else if (!_position.isTracking() ||
				   (_nextEvent->event == 0xFF && _nextEvent->ext.type == 0x2F)) {
			_position.stopTracking(subtrack);
			if (!_position.isTracking()) {
				// warning("MidiParser::hangAllActiveNotes(): Hit End of Track with active notes
				// left");
				sendRemainingNoteOffs(tempActive);
				break;
			}
		}

		_position._lastEventTick = eventTick;
		_position._subtracks[subtrack]._lastEventTick = eventTick;
	}

	_position = currentPos;
}

void MidiParser::restoreTracking(const Tracker &position, EventInfo *event,
								 const EventInfo *subtracks) {
	_position = position;
	_nextEvent = event;
	for (int i = 0; i < _numSubtracks[_activeTrack]; i++)
		_nextSubtrackEvents[i] = subtracks[i];
}

bool MidiParser::seekToTick(uint32 tick, bool fireEvents, bool dontSendNoteOn) {
	if (tick > 0) {
		while (true) {
			EventInfo &info = *_nextEvent;
			uint8 subtrack = info.subtrack;
			uint32 eventTick = _position._subtracks[subtrack]._lastEventTick + info.delta;
			if (eventTick >= tick) {
				_position._playTime += (tick - _position._lastEventTick) * _psecPerTick;
				_position._playTick = tick;
				break;
			}

			// Some special processing for the fast-forward case
			if (info.command() == 0x9 && dontSendNoteOn) {
				// Don't send note on; doing so creates a "warble" with
				// some instruments on the MT-32. Refer to bug #9262
			} else if (info.event == 0xFF && info.ext.type == 0x2F) {
				// End of track
				_position.stopTracking(info.subtrack);
				if (!_position.isTracking()) {
					// This means that we failed to find the right tick.
					return false;
				}
			} else {
				processEvent(info, fireEvents);
			}

			uint32 eventTime =
				_position._lastEventTime + (eventTick - _position._lastEventTick) * _psecPerTick;
			advanceTracking(subtrack, eventTick, eventTime);
		}
	}

	return true;
}

bool MidiParser::jumpToTick(uint32 tick, bool fireEvents, bool stopNotes, bool dontSendNoteOn) {
	if (_activeTrack >= _numTracks || _pause)
		return false;

	assert(!_jumpingToTick); // This function is not re-entrant
	_jumpingToTick = true;

	Tracker currentPos(_position);
	EventInfo *currentEvent = _nextEvent;
	EventInfo currentSubtrackEvents[MAXIMUM_SUBTRACKS];
	for (int i = 0; i < _numSubtracks[_activeTrack]; i++) {
		currentSubtrackEvents[i] = _nextSubtrackEvents[i];
	}

	resetTracking();
	for (int i = 0; i < _numSubtracks[_activeTrack]; i++) {
		_position._subtracks[i]._playPos = _tracks[_activeTrack][i];
		parseNextEvent(_nextSubtrackEvents[i]);
	}
	determineNextEvent();
	if (!seekToTick(tick, fireEvents, dontSendNoteOn)) {
		restoreTracking(currentPos, currentEvent, currentSubtrackEvents);
		_jumpingToTick = false;
		return false;
	}

	if (stopNotes) {
		if (!_smartJump || !currentPos.isTracking()) {
			allNotesOff();
		} else {
			Tracker targetPosition(_position);
			EventInfo *targetEvent = _nextEvent;
			EventInfo targetSubtrackEvents[MAXIMUM_SUBTRACKS];
			for (int i = 0; i < _numSubtracks[_activeTrack]; i++) {
				targetSubtrackEvents[i] = _nextSubtrackEvents[i];
			}

			restoreTracking(currentPos, currentEvent, currentSubtrackEvents);
			hangAllActiveNotes();

			restoreTracking(targetPosition, targetEvent, targetSubtrackEvents);
		}
	}

	_abortParse = true;
	_jumpingToTick = false;
	return true;
}
