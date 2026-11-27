# Help desk — pseudocode

The waiting line is a circular array. The undo history is a fixed array with the top at the back. Neither one is `std::queue` or `std::stack`.

`front` is the physical index of the first ticket. Logical index `i` (0 is the person at the front) is stored at `(front + i) mod capacity`.

## Enqueue and dequeue

```
enqueue(ticket):
    if size = capacity: fail
    data[(front + size) mod capacity] ← ticket
    size ← size + 1

dequeue():
    if size = 0: fail
    ticket ← data[front]
    front ← (front + 1) mod capacity
    size ← size - 1
    return ticket
```

Both are O(1). Serving a ticket is a dequeue. Adding a ticket is an enqueue at the rear.

## Cancel, and putting a ticket back

Cancel deletes one logical index and closes the hole by sliding the tail forward. Tickets in front of the hole do not move, and the relative order of the others does not change.

```
removeAt(index):
    if index is out of range: fail
    ticket ← logical(index)
    if index = 0:
        front ← (front + 1) mod capacity
    else if index = size - 1:
        do nothing to the cells
    else:
        for i ← index, index + 1, …, size - 2:
            logical(i) ← logical(i + 1)
    size ← size - 1
    return ticket

insertAt(index, ticket):
    if size = capacity, or index is out of range: fail
    if index = 0:
        front ← (front - 1) mod capacity
        data[front] ← ticket
    else if index = size:
        logical(size) ← ticket
    else:
        for i ← size, size - 1, …, index + 1:
            logical(i) ← logical(i - 1)
        logical(index) ← ticket
    size ← size + 1
```

The copy runs from the rear toward the hole, so a cell is read before it is overwritten. The extra physical cell exists because the queue is not full. Insert at the front and remove at the front are the undo of serve and the serve itself, and both stay O(1). A cancel in the middle is O(n).

## Undo

Every successful add, serve, and cancel pushes one record: the kind, the ticket, the logical index, and the next id from before the command. Undo pops that record and does not push another one.

```
undo add:
    the added ticket is still at the rear, because a later command would be on top of the stack
    remove the rear
    next id ← the id this add used

undo serve:
    insert the ticket at index 0
    drop it off the served log

undo cancel:
    insert the ticket at the index it was removed from
```

Three undos in a row walk those steps three times, so the waiting line, the next id, and the served log match the earlier desk.

Load replaces the queue from the file and clears the stack. The old actions describe tickets that are no longer the queue, so they are not undone. Save writes the waiting line from front to rear and does not write the stack.

## One day, k agents

The live queue's estimated wait is the sum of the minutes in front of a ticket: one agent, starting now, no idle time. The day simulation is a different question. Each row has an arrival minute, and k agents work in parallel.

```
simulate(tickets, k):
    sort the tickets by arrival, keeping file order when arrivals tie
    free[1..k] ← 0
    for each ticket in that order:
        agent ← the i with the smallest free[i]; the smaller i wins a tie
        start ← max(free[agent], ticket.arrival)
        wait ← start - ticket.arrival
        free[agent] ← start + ticket.minutes
```

The wait does not include the ticket's own minutes. That is the same idea as the estimated wait on the live line.
