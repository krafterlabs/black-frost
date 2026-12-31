#include "fakeWindow.h"

#include <application/inputActions.h>

#include <doctest/doctest.h>

namespace
{
    using bfrost::platform::Button;

    std::vector<bfrost::application::ButtonPair> MoveRight()
    {
        return {{Button::A, Button::D}, {Button::Left, Button::Right}};
    }

    TEST_CASE("InputActionsAnyBoundKeyMovesTheAxis")
    {
        FakeWindowState state;
        FakeWindow window{state};
        bfrost::application::InputActions input;
        const bfrost::application::ActionId move = input.AddAxis(MoveRight());
        state.Down = {Button::Left};

        input.Read(window);

        CHECK(input.Axis(move) == -1.0F);
    }

    TEST_CASE("InputActionsKeyboardTakenByTheEditorKeepsKeysFromTheGameButNotTheMouse")
    {
        FakeWindowState state;
        FakeWindow window{state};
        bfrost::application::InputActions input;
        const bfrost::application::ActionId move = input.AddAxis(MoveRight());
        const bfrost::application::ActionId fire = input.AddButton({Button::MouseLeft});
        state.Down = {Button::Left, Button::MouseLeft};

        input.Read(window, false, true);

        CHECK(input.Axis(move) == 0.0F);
        CHECK(input.IsDown(fire));
    }

    TEST_CASE("InputActionsWindowWithoutFocusIsReportedOnEveryRead")
    {
        FakeWindowState state;
        FakeWindow window{state};
        bfrost::application::InputActions input;
        input.Read(window);
        state.IsFocused = false;

        input.Read(window);
        const bool wasFocused = input.IsFocused();
        input.Read(window);

        CHECK_FALSE(wasFocused);
        CHECK_FALSE(input.IsFocused());
    }

    TEST_CASE("InputActionsWindowThatGetsFocusBackIsFocused")
    {
        FakeWindowState state;
        FakeWindow window{state};
        bfrost::application::InputActions input;
        state.IsFocused = false;
        input.Read(window);
        state.IsFocused = true;

        input.Read(window);

        CHECK(input.IsFocused());
    }

    TEST_CASE("InputActionsDefaultIdIsStill")
    {
        FakeWindowState state;
        FakeWindow window{state};
        bfrost::application::InputActions input;
        input.AddAxis(MoveRight());
        state.Down = {Button::D};

        input.Read(window);

        CHECK(input.Axis(bfrost::application::ActionId{}) == 0.0F);
    }

    TEST_CASE("InputActionsTwoKeysTheSameWayStayWithinOne")
    {
        FakeWindowState state;
        FakeWindow window{state};
        bfrost::application::InputActions input;
        const bfrost::application::ActionId move = input.AddAxis(MoveRight());
        state.Down = {Button::D, Button::Right};

        input.Read(window);

        CHECK(input.Axis(move) == 1.0F);
    }

    TEST_CASE("InputActionsOppositeKeysCancel")
    {
        FakeWindowState state;
        FakeWindow window{state};
        bfrost::application::InputActions input;
        const bfrost::application::ActionId move = input.AddAxis(MoveRight());
        state.Down = {Button::A, Button::D};

        input.Read(window);

        CHECK(input.Axis(move) == 0.0F);
    }

    TEST_CASE("InputActionsReleasedKeyStopsTheAxis")
    {
        FakeWindowState state;
        FakeWindow window{state};
        bfrost::application::InputActions input;
        const bfrost::application::ActionId move = input.AddAxis(MoveRight());
        state.Down = {Button::D};
        input.Read(window);
        state.Down.clear();

        input.Read(window);

        CHECK(input.Axis(move) == 0.0F);
    }

    TEST_CASE("InputActionsTwoActionsKeepTheirOwnValues")
    {
        FakeWindowState state;
        FakeWindow window{state};
        bfrost::application::InputActions input;
        const bfrost::application::ActionId move = input.AddAxis(MoveRight());
        const bfrost::application::ActionId jump = input.AddAxis({{Button::Down, Button::Up}});
        state.Down = {Button::Up};

        input.Read(window);

        CHECK(input.Axis(move) == 0.0F);
        CHECK(input.Axis(jump) == 1.0F);
    }

    TEST_CASE("ReadOneSidedBindingIgnoresEveryOtherKey")
    {
        FakeWindowState state;
        state.Down = {Button::Left, Button::A};
        FakeWindow window{state};
        bfrost::application::InputActions input;
        const auto fire = input.AddAxis({{Button::None, Button::P}});

        input.Read(window);

        CHECK(input.Axis(fire) == 0.0F);
        CHECK_FALSE(input.WasPressed(fire));
    }
}  // namespace
