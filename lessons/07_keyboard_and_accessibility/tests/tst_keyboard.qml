import QtQuick
import QtTest
import Lesson07

TestCase {
    id: testCase

    name: "KeyboardAndAccessibility"
    width: 600
    height: 480
    visible: true
    when: windowShown

    Component {
        id: workspaceComponent

        Workspace {
            width: 600
            height: 480
        }
    }

    function create() {
        const workspace = createTemporaryObject(workspaceComponent, testCase)
        workspace.addButton.forceActiveFocus(Qt.TabFocusReason)
        verify(workspace.addButton.activeFocus)
        return workspace
    }

    function test_space_presses_the_focused_button() {
        const workspace = create()
        keyClick(Qt.Key_Space)
        compare(workspace.items, 1)
        keyClick(Qt.Key_Return)
        compare(workspace.items, 2)
    }

    function test_shortcuts() {
        const workspace = create()
        keyClick(Qt.Key_N, Qt.ControlModifier)
        keyClick(Qt.Key_N, Qt.ControlModifier)
        compare(workspace.items, 2)
        keyClick(Qt.Key_D, Qt.ControlModifier)
        compare(workspace.items, 1)
    }

    function test_tab_order() {
        const workspace = create()
        const remove = findChild(workspace, "removeButton")
        const reset = findChild(workspace, "resetButton")
        const field = findChild(workspace, "nameField")

        keyClick(Qt.Key_Tab)
        verify(remove.activeFocus)
        keyClick(Qt.Key_Tab)
        verify(reset.activeFocus)
        keyClick(Qt.Key_Tab)
        verify(field.activeFocus)
        keyClick(Qt.Key_Tab)
        verify(workspace.ratingBar.activeFocus)
        // The last control hands the focus back to the first one.
        keyClick(Qt.Key_Tab)
        verify(workspace.addButton.activeFocus)
        // Shift+Tab goes backwards.
        keyClick(Qt.Key_Tab, Qt.ShiftModifier)
        verify(workspace.ratingBar.activeFocus)
    }

    function test_rating_bar_keys() {
        const workspace = create()
        const bar = workspace.ratingBar
        bar.forceActiveFocus(Qt.TabFocusReason)
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Right)
        keyClick(Qt.Key_Right)
        compare(bar.rating, 3)
        keyClick(Qt.Key_Left)
        compare(bar.rating, 2)
        keyClick(Qt.Key_End)
        compare(bar.rating, 5)
        keyClick(Qt.Key_Right)
        compare(bar.rating, 5)
        keyClick(Qt.Key_Home)
        compare(bar.rating, 0)
    }

    function test_accessible_name_follows_the_value() {
        const workspace = create()
        const bar = workspace.ratingBar
        compare(bar.accessibleName, "Rating, 0 of 5")
        bar.rating = 4
        compare(bar.accessibleName, "Rating, 4 of 5")
    }
}
