import QtQuick
import QtTest
import Lesson12
import Lesson12.Components

TestCase {
    id: testCase

    name: "ModulesAndComponents"
    when: windowShown

    Component {
        id: windowComponent

        Main {}
    }

    Component {
        id: counterComponent

        Counter {
            maximum: 3
        }
    }

    function test_counter_interface() {
        const counter = createTemporaryObject(counterComponent, testCase)
        const spy = createTemporaryObject(spyComponent, testCase, { target: counter })
        compare(counter.value, 0)
        counter.increment()
        counter.increment()
        counter.increment()
        compare(counter.value, 3)
        compare(spy.count, 0)
        counter.increment()
        compare(counter.value, 3)
        compare(spy.count, 1)
        counter.decrement()
        compare(counter.value, 2)
    }

    Component {
        id: spyComponent

        SignalSpy {
            signalName: "limitReached"
        }
    }

    function test_singleton_is_shared() {
        compare(Colors.accent.toString(), "#1f5fbf")
    }

    function test_badge_appears_when_the_limit_is_reached() {
        const window = createTemporaryObject(windowComponent, testCase)
        const eggs = findChild(window.contentItem, "eggs")
        const badge = findChild(window.contentItem, "fullBadge")
        compare(badge.visible, false)
        eggs.value = 6
        compare(badge.visible, true)
    }

    function test_badges_created_from_code() {
        const window = createTemporaryObject(windowComponent, testCase)
        const row = findChild(window.contentItem, "badges")
        const before = row.children.length
        findChild(window.contentItem, "addBadgeButton").clicked()
        findChild(window.contentItem, "addBadgeButton").clicked()
        compare(row.children.length, before + 2)
    }

    function test_loader_creates_the_item_on_demand() {
        const window = createTemporaryObject(windowComponent, testCase)
        const loader = findChild(window.contentItem, "detailsLoader")
        compare(loader.item, null)
        findChild(window.contentItem, "detailsButton").clicked()
        verify(loader.item !== null)
        compare(loader.item.objectName, "detailsText")
        findChild(window.contentItem, "detailsButton").clicked()
        compare(loader.item, null)
    }
}
