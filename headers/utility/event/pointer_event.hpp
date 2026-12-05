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

#pragma once

#include <cstdint>
#include <memory>
#include <ostream>

#include "utility/math/vector.hpp"

#include "utility/event/event.hpp"

namespace utility::event
{

	/**
	 * @brief Pointer event for touch and pen input.
	 *
	 * Represents a pointer action at a position in surface pixels, with the
	 * origin at the top-left. A pointer keeps the same identifier for the
	 * duration of a touch, so multi-touch consumers can track fingers
	 * independently. Mouse events remain the desktop button contract;
	 * platforms may also emit pointer events with Kind::Mouse.
	 */
	class PointerEvent: public Event
	{
		public:
		using PointerId = std::uint32_t; /**< Stable pointer identifier type */
		using SurfacePosition =
			math::Vector2F; /**< Surface position (x, y) in pixels */

		/**
		 * @brief Pointer action phase.
		 */
		enum class Phase : std::uint8_t {
			Unknown = 0,
			Down	= 1,
			Move	= 2,
			Up		= 3,
			Cancel	= 4,
		};

		/**
		 * @brief Device kind that produced the pointer.
		 */
		enum class Kind : std::uint8_t {
			Unknown = 0,
			Touch	= 1,
			Mouse	= 2,
			Pen		= 3,
		};

		/**
		 * @brief Factory for creating PointerEvent instances.
		 */
		class Factory: public Event::AbstractFactory
		{
			public:
			~Factory(void) override;

			/**
			 * @brief Create a PointerEvent as a base Event pointer.
			 * @return Newly created PointerEvent as std::shared_ptr<Event>.
			 */
			std::shared_ptr<Event> create(void) const override;

			/**
			 * @brief Create a strongly-typed PointerEvent.
			 * @return Newly created PointerEvent as
			 * std::shared_ptr<PointerEvent>.
			 */
			std::shared_ptr<PointerEvent> createTyped(void) const;
		};

		private:
		PointerId _pointerId { 0 };		 /**< Stable pointer identifier */
		Phase _phase { Phase::Unknown }; /**< Current pointer phase */
		Kind _kind { Kind::Unknown };	 /**< Pointer device kind */
		SurfacePosition _position {
			0, 0
		}; /**< Position in surface pixels (origin top-left) */
		float _pressure { 0.0f }; /**< Normalized pressure in [0, 1]; 0 when
									 not reported */
		std::uint64_t _timestamp {
			0
		}; /**< Monotonic milliseconds; only differences are meaningful */

		public:
		/**
		 * @brief Default constructor.
		 */
		explicit PointerEvent(void);

		/**
		 * @brief Default destructor.
		 */
		~PointerEvent(void) override;

		/**
		 * @brief Set the pointer identifier.
		 * @param pointerId Stable identifier, valid for the duration of a
		 * touch. 0 is a valid identifier.
		 * @return Reference to this PointerEvent for method chaining.
		 */
		PointerEvent &setPointerId(const PointerId pointerId) noexcept;

		/**
		 * @brief Get the pointer identifier.
		 * @return The pointer identifier.
		 */
		PointerId getPointerId(void) const noexcept;

		/**
		 * @brief Set the pointer phase.
		 * @param phase The pointer action phase.
		 * @return Reference to this PointerEvent for method chaining.
		 */
		PointerEvent &setPhase(const Phase phase) noexcept;

		/**
		 * @brief Get the pointer phase.
		 * @return The pointer action phase.
		 */
		Phase getPhase(void) const noexcept;

		/**
		 * @brief Set the device kind that produced the pointer.
		 * @param kind The pointer device kind.
		 * @return Reference to this PointerEvent for method chaining.
		 */
		PointerEvent &setKind(const Kind kind) noexcept;

		/**
		 * @brief Get the device kind that produced the pointer.
		 * @return The pointer device kind.
		 */
		Kind getKind(void) const noexcept;

		/**
		 * @brief Set the pointer position.
		 * @param position Position in surface pixels, origin top-left.
		 * @return Reference to this PointerEvent for method chaining.
		 */
		PointerEvent &setPosition(const SurfacePosition &position) noexcept;

		/**
		 * @brief Get the pointer position.
		 * @return Position in surface pixels, origin top-left.
		 */
		SurfacePosition getPosition(void) const noexcept;

		/**
		 * @brief Set the normalized pressure.
		 * @param pressure Pressure in [0, 1]; 0 when the device does not
		 * report pressure.
		 * @return Reference to this PointerEvent for method chaining.
		 */
		PointerEvent &setPressure(const float pressure) noexcept;

		/**
		 * @brief Get the normalized pressure.
		 * @return Pressure in [0, 1]; 0 when the device does not report
		 * pressure.
		 */
		float getPressure(void) const noexcept;

		/**
		 * @brief Set the event timestamp.
		 * @param timestamp Milliseconds on a monotonic clock chosen by the
		 * producer; only differences between events from the same producer
		 * are meaningful.
		 * @return Reference to this PointerEvent for method chaining.
		 */
		PointerEvent &setTimestamp(const std::uint64_t timestamp) noexcept;

		/**
		 * @brief Get the event timestamp.
		 * @return Milliseconds on the producer's monotonic clock.
		 */
		std::uint64_t getTimestamp(void) const noexcept;
	};

	/**
	 * @brief Stream insertion operator for PointerEvent.
	 * @param stream The output stream.
	 * @param pointerEvent The PointerEvent to output.
	 * @return Reference to the output stream.
	 */
	std::ostream &operator<<(std::ostream &stream,
							 const PointerEvent &pointerEvent);

}	 // namespace utility::event
