#include "fakeWindow.h"

#include <application/inputActions.h>

#include <doctest/doctest.h>

namespace {
    using bfrost::platform::Key;
    using bfrost::platform::PadAxis;
    using bfrost::platform::PadButton;

    bfrost::application::AxisBinding MoveRight() {
        return {{{Key::A, Key::D}, {Key::Left, Key::Right}},
                {{PadButton::DpadLeft, PadButton::DpadRight}},
                {PadAxis::LeftX}};
    }

    TEST_CASE("InputActionsAnyBoundKeyMovesTheAxis") {
        // Arrange
        FakeHost host;
        const FakeWindow window{host};
        bfrost::application::InputActions input;
        const bfrost::application::ActionId move = input.AddAxis(MoveRight());
        host.Keys = {Key::Left};

        // Act
        input.Read(window);

        // Assert
        CHECK(input.Axis(move) == -1.0F);
    }

    TEST_CASE("InputActionsKeyAndPadTogetherStayWithinOne") {
        // Arrange
        FakeHost host;
        const FakeWindow window{host};
        bfrost::application::InputActions input;
        const bfrost::application::ActionId move = input.AddAxis(MoveRight());
        host.Keys = {Key::D};
        host.Buttons = {PadButton::DpadRight};
        host.Stick = 1.0F;

        // Act
        input.Read(window);

        // Assert
        CHECK(input.Axis(move) == 1.0F);
    }

    TEST_CASE("InputActionsStickInsideTheDeadZoneIsStill") {
        // Arrange
        FakeHost host;
        const FakeWindow window{host};
        bfrost::application::InputActions input;
        const bfrost::application::ActionId move = input.AddAxis(MoveRight());
        host.Stick = 0.15F;

        // Act
        input.Read(window);

        // Assert
        CHECK(input.Axis(move) == 0.0F);
    }

    TEST_CASE("InputActionsStickInsideAWiderDeadZoneIsStill") {
        // Arrange
        FakeHost host;
        const FakeWindow window{host};
        bfrost::application::InputActions input{0.6F};
        const bfrost::application::ActionId move = input.AddAxis(MoveRight());
        host.Stick = 0.5F;

        // Act
        input.Read(window);

        // Assert
        CHECK(input.Axis(move) == 0.0F);
    }

    TEST_CASE("InputActionsStickBeyondTheDeadZoneGivesItsValue") {
        // Arrange
        FakeHost host;
        const FakeWindow window{host};
        bfrost::application::InputActions input;
        const bfrost::application::ActionId move = input.AddAxis(MoveRight());
        host.Stick = -0.5F;

        // Act
        input.Read(window);

        // Assert
        CHECK(input.Axis(move) == -0.5F);
    }
}  // namespace
