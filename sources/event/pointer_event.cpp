/*
 Copyright (c) 2026 ETIB Corporation

 Permission is hereby granted, free of charge, to any person obtaining a copy of
 this software and associated documentation files (the "Software"), to deal in
 the Software without restriction, including without limitation the rights to
 use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
 of the Software, and to permit persons to whom the Software is furnished to do
 so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in all
 copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 SOFTWARE.
 */

#include "utility/event/pointer_event.hpp"

namespace utility::event
{

	PointerEvent::Factory::~Factory(void) = default;

	std::shared_ptr<Event> PointerEvent::Factory::create(void) const
	{
		return std::make_unique<PointerEvent>();
	}

	std::shared_ptr<PointerEvent> PointerEvent::Factory::createTyped(void) const
	{
		return std::make_unique<PointerEvent>();
	}

	PointerEvent::PointerEvent(void) = default;

	PointerEvent::~PointerEvent(void) = default;

	PointerEvent &PointerEvent::setPointerId(const PointerId pointerId) noexcept
	{
		_pointerId = pointerId;
		return *this;
	}

	PointerEvent::PointerId PointerEvent::getPointerId(void) const noexcept
	{
		return _pointerId;
	}

	PointerEvent &PointerEvent::setPhase(const Phase phase) noexcept
	{
		_phase = phase;
		return *this;
	}

	PointerEvent::Phase PointerEvent::getPhase(void) const noexcept
	{
		return _phase;
	}

	PointerEvent &PointerEvent::setKind(const Kind kind) noexcept
	{
		_kind = kind;
		return *this;
	}

	PointerEvent::Kind PointerEvent::getKind(void) const noexcept
	{
		return _kind;
	}

	PointerEvent &
		PointerEvent::setPosition(const SurfacePosition &position) noexcept
	{
		_position = position;
		return *this;
	}

	PointerEvent::SurfacePosition PointerEvent::getPosition(void) const noexcept
	{
		return _position;
	}

	PointerEvent &PointerEvent::setPressure(const float pressure) noexcept
	{
		_pressure = pressure;
		return *this;
	}

	float PointerEvent::getPressure(void) const noexcept
	{
		return _pressure;
	}

	PointerEvent &
		PointerEvent::setTimestamp(const std::uint64_t timestamp) noexcept
	{
		_timestamp = timestamp;
		return *this;
	}

	std::uint64_t PointerEvent::getTimestamp(void) const noexcept
	{
		return _timestamp;
	}

	std::ostream &operator<<(std::ostream &stream,
							 const PointerEvent &pointerEvent)
	{
		stream << "PointerEvent(id: " << pointerEvent.getPointerId()
			   << ", phase: " << static_cast<int>(pointerEvent.getPhase())
			   << ", kind: " << static_cast<int>(pointerEvent.getKind())
			   << ", position: " << pointerEvent.getPosition()
			   << ", pressure: " << pointerEvent.getPressure()
			   << ", timestamp: " << pointerEvent.getTimestamp() << ")";
		return stream;
	}

}	 // namespace utility::event
