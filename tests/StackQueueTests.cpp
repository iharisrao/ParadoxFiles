#include <string>
#include "TestHelpers.h"
#include "Tests.h"
#include "ds/Queue.h"
#include "ds/Stack.h"
#include "models/Action.h"

void runStackQueueTests()
{
    TestHelpers::section("Stack and Queue");

    Stack<int> stack;
    int number = 0;

    TestHelpers::check(stack.isEmpty() && stack.size() == 0, "new stack is empty");
    TestHelpers::check(!stack.pop(number) && !stack.peek(number), "pop and peek on an empty stack fail");

    stack.push(10);
    stack.push(20);
    stack.push(30);
    TestHelpers::check(stack.size() == 3 && stack.peek(number) && number == 30, "peek shows the last pushed value");
    TestHelpers::check(stack.size() == 3, "peek does not remove the value");

    bool lifo = stack.pop(number) && number == 30;
    lifo = lifo && stack.pop(number) && number == 20;
    lifo = lifo && stack.pop(number) && number == 10;
    TestHelpers::check(lifo, "pop returns values in LIFO order (30, 20, 10)");
    TestHelpers::check(stack.isEmpty() && !stack.pop(number), "pop on an emptied stack fails");

    stack.push(5);
    TestHelpers::check(stack.peek(number) && number == 5 && stack.size() == 1, "push works again after the stack was empty");

    for (int i = 0; i < 1000; i++) {
        stack.push(i);
    }
    bool order = true;
    for (int i = 999; i >= 0; i--) {
        order = order && stack.pop(number) && number == i;
    }
    TestHelpers::check(order && stack.size() == 1, "1000 pushes and pops keep LIFO order");
    stack.clear();
    TestHelpers::check(stack.isEmpty() && stack.size() == 0, "clear empties the stack");

    Stack<Action> undoStack;
    Action added;
    added.type = ActionType::AddPerson;
    added.label = "Added P007";
    Action deleted;
    deleted.type = ActionType::DeleteEvidence;
    deleted.label = "Deleted E003";
    undoStack.push(added);
    undoStack.push(deleted);
    Action undone;
    TestHelpers::check(undoStack.pop(undone) && undone.label == "Deleted E003" && undone.type == ActionType::DeleteEvidence,
        "undo takes the most recent action first");
    TestHelpers::check(undoStack.pop(undone) && undone.label == "Added P007", "then the older action");

    Queue<std::string> interviews;
    std::string witness;

    TestHelpers::check(interviews.isEmpty() && interviews.size() == 0, "new queue is empty");
    TestHelpers::check(!interviews.dequeue(witness) && !interviews.front(witness), "dequeue and front on an empty queue fail");

    interviews.enqueue("P004");
    interviews.enqueue("P005");
    interviews.enqueue("P006");
    TestHelpers::check(interviews.size() == 3 && interviews.front(witness) && witness == "P004", "front shows the first enqueued value");
    TestHelpers::check(interviews.getAt(2, witness) && witness == "P006", "getAt 2 gives the rear value");
    TestHelpers::check(!interviews.getAt(3, witness) && !interviews.getAt(-1, witness), "getAt outside the range fails");
    TestHelpers::check(interviews.contains("P005") && !interviews.contains("P001"), "contains finds only queued values");

    TestHelpers::check(interviews.dequeue(witness) && witness == "P004", "dequeue returns the first value (FIFO)");
    interviews.enqueue("P007");
    bool fifo = interviews.dequeue(witness) && witness == "P005";
    fifo = fifo && interviews.dequeue(witness) && witness == "P006";
    fifo = fifo && interviews.dequeue(witness) && witness == "P007";
    TestHelpers::check(fifo, "values leave in the same order they came in");
    TestHelpers::check(interviews.isEmpty() && !interviews.dequeue(witness), "dequeue on an emptied queue fails");

    interviews.enqueue("P009");
    TestHelpers::check(interviews.front(witness) && witness == "P009" && interviews.size() == 1,
        "enqueue works again after the queue was empty");

    interviews.enqueue("P010");
    interviews.clear();
    TestHelpers::check(interviews.isEmpty() && interviews.size() == 0 && !interviews.front(witness), "clear empties the queue");
}