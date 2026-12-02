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

#include "audio/miles_timbres.h"

namespace Audio {
static Native::SeekableReadStream *selectTimbreStream(bool preferOPL3,
													  Native::SeekableReadStream *adlib,
													  Native::SeekableReadStream *opl3) {
	if (preferOPL3 && opl3)
		return opl3;
	return adlib ? adlib : opl3;
}

static Native::Path selectTimbreFile(bool preferOPL3, Native::File &file, const Native::Path &adlib,
									 const Native::Path &opl3) {
	const Native::Path &preferred = preferOPL3 ? opl3 : adlib;
	const Native::Path &fallback = preferOPL3 ? adlib : opl3;
	if (!preferred.empty() && file.exists(preferred))
		return preferred;
	if (!fallback.empty() && file.exists(fallback))
		return fallback;
	return Native::Path();
}

static uint16 countTimbreEntries(const byte *data, uint32 size) {
	uint16 count = 0;
	uint32 offset = 0;
	while (1) {
		if (size < 6)
			error("MILES-ADLIB: unexpected EOF in instrument file");
		const byte patch = data[offset++];
		const byte bank = data[offset++];
		if (bank == 0xFF && patch == 0xFF)
			break;
		offset += 4;
		count++;
	}
	if (count == 0)
		error("MILES-ADLIB: no instruments in instrument file");
	return count;
}

static void readTimbreEntries(const byte *streamDataPtr, InstrumentEntry *instrumentTablePtr) {
	InstrumentEntry *instrumentPtr;
	uint32 fileDataOffset, fileDataLeft;
	const uint32 fileSize = 0;
	byte curBankId, curPatchId;
	uint32 instrumentOffset;
	uint16 instrumentDataSize;
	// Now actually read all entries
	instrumentPtr = instrumentTablePtr;

	fileDataOffset = 0;
	fileDataLeft = fileSize;
	while (1) {
		curPatchId = streamDataPtr[fileDataOffset++];
		curBankId = streamDataPtr[fileDataOffset++];

		if ((curBankId == 0xFF) && (curPatchId == 0xFF))
			break;

		instrumentOffset = READ_LE_UINT32(streamDataPtr + fileDataOffset);
		fileDataOffset += 4;

		instrumentPtr->bankId = curBankId;
		instrumentPtr->patchId = curPatchId;

		instrumentDataSize = READ_LE_UINT16(streamDataPtr + instrumentOffset);
		if (instrumentDataSize != 14)
			error("MILES-ADLIB: unsupported instrument size");

		instrumentPtr->transposition = (signed char)streamDataPtr[instrumentOffset + 2];
		instrumentPtr->reg20op1 = streamDataPtr[instrumentOffset + 3];
		instrumentPtr->reg40op1 = streamDataPtr[instrumentOffset + 4];
		instrumentPtr->reg60op1 = streamDataPtr[instrumentOffset + 5];
		instrumentPtr->reg80op1 = streamDataPtr[instrumentOffset + 6];
		instrumentPtr->regE0op1 = streamDataPtr[instrumentOffset + 7];
		instrumentPtr->regC0 = streamDataPtr[instrumentOffset + 8];
		instrumentPtr->reg20op2 = streamDataPtr[instrumentOffset + 9];
		instrumentPtr->reg40op2 = streamDataPtr[instrumentOffset + 10];
		instrumentPtr->reg60op2 = streamDataPtr[instrumentOffset + 11];
		instrumentPtr->reg80op2 = streamDataPtr[instrumentOffset + 12];
		instrumentPtr->regE0op2 = streamDataPtr[instrumentOffset + 13];

		// Instrument read, next instrument please
		instrumentPtr++;
	}
}

MidiDriver_Multisource *MidiDriver_Miles_AdLib_create(const Native::Path &filenameAdLib,
													  const Native::Path &filenameOPL3,
													  Native::SeekableReadStream *streamAdLib,
													  Native::SeekableReadStream *streamOPL3) {
	// Load adlib instrument data from file SAMPLE.AD (OPL3: SAMPLE.OPL)
	Native::Path timbreFilename;
	Native::SeekableReadStream *timbreStream = nullptr;

	bool preferOPL3 = false;

	Native::File *fileStream = new Native::File();
	uint32 fileSize = 0;
	uint32 fileDataOffset = 0;
	uint32 fileDataLeft = 0;

	uint32 streamSize = 0;
	byte *streamDataPtr = nullptr;

	byte curBankId = 0;
	byte curPatchId = 0;

	InstrumentEntry *instrumentTablePtr = nullptr;
	uint16 instrumentTableCount = 0;
	InstrumentEntry *instrumentPtr = nullptr;
	uint32 instrumentOffset = 0;
	uint16 instrumentDataSize = 0;

	// Logic:
	// We prefer OPL3 timbre data in case OPL3 is available in ScummVM
	// If it's not or OPL3 timbre data is not available, we go for AdLib timbre data
	// And if OPL3 is not available in ScummVM and also AdLib timbre data is not available,
	// we then still go for OPL3 timbre data.
	//
	// Note: for most games OPL3 timbre data + AdLib timbre data is the same.
	//       And at least in theory we should still be able to use OPL3 timbre data even for AdLib.
	//       However there is a special OPL3-specific timbre format, which is currently not
	//       supported. In this case the error message "unsupported instrument size" should appear.
	//       I haven't found a game that uses it, which is why I haven't implemented it yet.

	if (OPL::Config::detect(OPL::Config::kOpl3) >= 0) {
		// OPL3 available, prefer OPL3 timbre data because of this
		preferOPL3 = true;
	}

	timbreStream = selectTimbreStream(preferOPL3, streamAdLib, streamOPL3);
	timbreFilename = selectTimbreFile(preferOPL3, *fileStream, filenameAdLib, filenameOPL3);
	if ((!filenameAdLib.empty() || !filenameOPL3.empty()) && timbreFilename.empty() &&
		!timbreStream) {
		if (filenameAdLib.empty())
			error("MILES-ADLIB: could not open timbre file (%s)",
				  filenameOPL3.toString('/').c_str());
		else if (filenameOPL3.empty())
			error("MILES-ADLIB: could not open timbre file (%s)",
				  filenameAdLib.toString('/').c_str());
		else
			error("MILES-ADLIB: could not open timbre file (%s or %s)",
				  filenameAdLib.toString('/').c_str(), filenameOPL3.toString('/').c_str());
	}

	if (!timbreFilename.empty()) {
		// Filename was passed to us and file exists (this is the common case for most games)
		// We prefer this situation

		if (!fileStream->open(timbreFilename))
			error("MILES-ADLIB: could not open timbre file (%s)",
				  timbreFilename.toString('/').c_str());

		streamSize = fileStream->size();

		streamDataPtr = new byte[streamSize];

		if (fileStream->read(streamDataPtr, streamSize) != streamSize)
			error("MILES-ADLIB: error while reading timbre file (%s)",
				  timbreFilename.toString('/').c_str());
		fileStream->close();

	} else if (timbreStream) {
		// Timbre data was passed directly (possibly read from resource file by caller)
		// Currently used by "Amazon Guardians of Eden", "Simon 2" and "Return To Zork"
		streamSize = timbreStream->size();

		streamDataPtr = new byte[streamSize];

		if (timbreStream->read(streamDataPtr, streamSize) != streamSize)
			error("MILES-ADLIB: error while reading timbre stream");

	} else {
		error("MILES-ADLIB: timbre filenames nor timbre stream were passed");
	}

	delete fileStream;

	// File is like this:
	// [patch:BYTE] [bank:BYTE] [patchoffset:UINT32]
	// ...
	// until patch + bank are both 0xFF, which signals end of header

	instrumentTableCount = countTimbreEntries(streamDataPtr, streamSize);

	// Allocate space for instruments
	instrumentTablePtr = new InstrumentEntry[instrumentTableCount];

	readTimbreEntries(streamDataPtr, instrumentTablePtr);

	// Free instrument file/stream data
	delete[] streamDataPtr;

	return createMilesDriver(instrumentTablePtr, instrumentTableCount);
}

} // namespace Audio
