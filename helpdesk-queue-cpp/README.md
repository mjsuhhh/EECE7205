# Help Desk Ticket System

EECE 7205 · Fundamentals of Computer Engineering · Fall 2026  
MyungJin Suh

A university IT help desk takes password resets, printer jobs, and Wi-Fi problems all day. Tickets are served in arrival order, an agent can undo the last action, and a manager can search, cancel, and print the line at any time. The waiting line is a circular array. The undo history is a fixed stack. The program does not use `std::queue` or `std::stack`.

## The problem

Each ticket has an id, a student name, a category, and the minutes the job needs. `add` gives the ticket the next id and puts it at the rear. `serve` takes the front ticket and records it as served. `print` lists the line from front to rear and the total minutes still waiting. `search` reports the position in line and the estimated wait, which is the sum of the minutes in front of that ticket. `cancel` deletes a ticket from the front, the middle, or the rear without reordering anyone else.

Every `add`, `serve`, and `cancel` pushes one record. `undo` pops it and reverses it. A cancelled ticket goes back to the index it was removed from. `load` reads a day from a CSV file. `save` writes the waiting line.

The estimated wait answers a different question from the day simulation. On the live line everyone is already here, so the wait is the work in front of you if one agent starts now. The simulation replays the day: each row has an arrival minute, and one or two agents take whoever has been waiting longest.

## Class design

| Class | What it holds |
|---|---|
| `Ticket` | id, student name, category, minutes |
| `TicketQueue` | circular array. `front` is the physical index of the first ticket. Logical index `i` is stored at `(front + i) mod capacity` |
| `ActionStack` | fixed array, top at the back. One `Action` per add, serve, and cancel: the kind, the ticket, the logical index, and the next id from before the command |
| `HelpDesk` | the queue, the stack, the served log, and the next id |

Enqueue, dequeue, undo of serve (insert at the front), and undo of add (drop the rear) are O(1). A cancel in the middle slides the tail forward, so it is O(n), and the other tickets keep their order. Search walks the line once.

| Operation | Queue | Stack |
|---|---|---|
| `add` | enqueue at the rear | push Add |
| `serve` | dequeue the front, append the served log | push Serve |
| `cancel` | remove that index | push Cancel, with the index |
| `undo` add | remove the rear, give the id back | pop |
| `undo` serve | insert at the front, drop the served log | pop |
| `undo` cancel | insert at the saved index | pop |
| `print`, `search` | read from front to rear | |
| `load` | replace the queue | clear. The old actions describe a line that is gone |
| `save` | write front to rear | not written |
| `simulate` | not used. The day is read from the file again | |

The queue and the stack each hold 256 records. A command that would overflow either one is refused, so an action is never applied without an undo record. `docs/pseudocode.md` is the same logic in short form.

## Data

`data/day.csv` is one day at the desk. Minute 0 is when the desk opens. Twenty-seven tickets arrive between minute 0 and minute 450, and the jobs add up to 367 minutes.

```
name,category,minutes,arrival
Maya Chen,password,6,0
Luis Ortega,printer,18,0
...
```

A name that contains a comma or a quote is quoted, and a quote inside a name is doubled. Sean's row is `"O'Brien, Sean",account,8,2`. The header names the columns, in any order. `student` is accepted for `name`. `id` is optional on the way in. Rows with no id are numbered from 1 in file order.

`save` writes the waiting line only:

```
id,name,category,minutes
1,Maya Chen,password,6
```

The served log and the undo stack are not in the file. Loading it back keeps the ids, and the next id is one past the largest id in the file. An empty file loads as an empty desk with the next id set to 1.

## Build and run

From this directory:

```bash
g++ -std=c++17 -O2 src/*.cpp -o helpdesk
./helpdesk
```

The same command with `-Wall -Wextra -pedantic` compiles with no warnings.

```bash
./helpdesk --test                 # milestone checks, exit 0 only if all pass
./helpdesk --simulate             # the day file, 1 agent and 2 agents
./helpdesk --simulate data/day.csv
./helpdesk data/day.csv           # load the file, then open the prompt
```

## Commands

| Command | What it does |
|---|---|
| `add NAME... CATEGORY MINUTES` | Enqueue a ticket. The last word is the minutes, the word before that is the category, and the rest is the name |
| `serve` | Dequeue the front ticket and record it as served |
| `print` | The line from front to rear, the minutes in front of each ticket, and the total |
| `search id ID` | Position in line and estimated wait |
| `search name TEXT` | The same for every name that contains `TEXT`, ignoring case |
| `cancel ID` | Delete that ticket. The others stay in order |
| `undo` | Reverse the last add, serve, or cancel |
| `load FILE` | Replace the queue from a CSV file and clear the undo stack |
| `save FILE` | Write the waiting queue |
| `simulate [FILE]` | Average and longest wait for 1 and 2 agents. Default file is `data/day.csv` |
| `served` | Tickets already served, oldest first |
| `status` | Waiting, served, next id, undo depth |
| `help` / `quit` | |

Minutes have to be a positive number. `search` and `cancel` do not push an undo record. `search` and `cancel` of an id that was already served say so, instead of pretending the ticket is still in line.

## Sample session

The lines after each `>` are what the program prints.

```
> add Maya Chen password 6
Added #1 Maya Chen (password, 6 min). 1 waiting.
> add Luis Ortega printer 18
Added #2 Luis Ortega (printer, 18 min). 2 waiting.
> add Priya Shah wifi 10
Added #3 Priya Shah (wifi, 10 min). 3 waiting.
> add Elena Vasquez software 25
Added #4 Elena Vasquez (software, 25 min). 4 waiting.
> print
4 tickets waiting, 59 min of work.
pos  id    name           category   minutes  est.wait
1    #1    Maya Chen      password         6         0
2    #2    Luis Ortega    printer         18         6
3    #3    Priya Shah     wifi            10        24
4    #4    Elena Vasquez  software        25        34
Total waiting: 59 min.
> search id 3
#3 Priya Shah (wifi, 10 min) is 3rd in line, estimated wait 24 min.
> search name PRIYA
#3 Priya Shah (wifi, 10 min) is 3rd in line, estimated wait 24 min.
> serve
Served #1 Maya Chen (password, 6 min). 3 still waiting.
> cancel 3
Cancelled #3 Priya Shah (wifi, 10 min), who was 2nd in line. 2 still waiting.
> print
2 tickets waiting, 43 min of work.
pos  id    name           category   minutes  est.wait
1    #2    Luis Ortega    printer         18         0
2    #4    Elena Vasquez  software        25        18
Total waiting: 43 min.
> undo
Undo cancel: #3 Priya Shah (wifi, 10 min) is back at position 2. 3 waiting.
> undo
Undo serve: #1 Maya Chen (password, 6 min) is back at the front of the line. 4 waiting.
> status
Waiting: 4   Served: 0   Next id: 5   Undo: 4
> load data/day.csv
Loaded 27 tickets from data/day.csv. Next id is 28.
Replaced the current desk. Undo history was cleared.
> search name Kim
2 tickets match "Kim":
#6 Chris Kim (password, 5 min) is 6th in line, estimated wait 67 min.
#13 Grace Kim (printer, 14 min) is 13th in line, estimated wait 167 min.
> save data/closing.csv
Saved 27 waiting tickets to data/closing.csv.
```

Priya's 24 minutes are Maya's 6 plus Luis's 18. After `serve` and `cancel` she is gone, and `undo` puts her back between Luis and Elena, which is where she was when she was cancelled. The second `undo` puts Maya back at the front and takes her off the served log. The 67 and 167 in the Kim search are the live line, not the day simulation: `load` puts all 27 tickets in line at once, and the estimate is the minutes in front of each of them.

`data/closing.csv` is the queue at save time. It is not part of the repository.

## Waiting times

`./helpdesk --simulate` replays `data/day.csv`. Tickets are taken in arrival order, and a tie keeps the file order. A ticket's wait is the minute service starts minus the minute it arrived. The job's own minutes are not part of the wait. With two agents, the ticket goes to the agent who is free sooner. If both are free at the same minute, agent 1 takes it. Both agents start free at minute 0.

The first four rows are the opening rush, and `--test` checks these waits.

| Ticket | Arrives | Job | Wait, 1 agent | Wait, 2 agents |
|---|---:|---:|---:|---:|
| Maya Chen | 0 | 6 | 0 | 0 |
| Luis Ortega | 0 | 18 | 6 | 0 |
| Priya Shah | 0 | 10 | 24 | 6 |
| O'Brien, Sean | 2 | 8 | 32 | 14 |

With one agent Maya occupies minutes 0–6, Luis 6–24, and Priya 24–34. Sean arrived at minute 2, so he waits until 34. With two agents Maya takes agent 1 until minute 6 and Luis takes agent 2 until minute 18. Priya starts on agent 1 at minute 6. Sean also wants agent 1, who is free at minute 16, so Sean waits 14 minutes. One agent finishes these four jobs at minute 42. Two agents finish them at minute 24.

The whole day:

```
data/day.csv
27 tickets, 367 min of work. Arrivals run from minute 0 to minute 450.
1 agent:  average wait 34.8 min (940 min total), longest 81 min, finish minute 456, 8 tickets did not wait
2 agents: average wait 3.2 min (87 min total), longest 15 min, finish minute 456, 18 tickets did not wait
Longest with 1 agent: #10 Noah Patel (password, 7 min), arrived minute 48, waited 81 min.
Longest with 2 agents: #8 Ben Carter (wifi, 12 min), arrived minute 28, waited 15 min.
```

| Agents | Average wait | Longest wait | Finish | No wait |
|---|---:|---|---:|---:|
| 1 | 34.8 min | 81 min, #10 Noah Patel, arrived minute 48 | 456 | 8 |
| 2 | 3.2 min | 15 min, #8 Ben Carter, arrived minute 28 | 456 | 18 |

940 / 27 is 34.814..., printed as 34.8. 87 / 27 is 3.222..., printed as 3.2.

Both staffings finish at minute 456. Nora Bennett arrives at minute 450, the desk is already free, and her 6-minute job ends at 456. The gap is the morning. One agent is still clearing the opening line when Noah arrives at minute 48, so Noah waits 81 minutes and service starts at minute 129. That agent is busy for 367 minutes and idle for the other 89 minutes of the span from 0 to 456, which is why the finish is not 367. Two agents absorb the same rush. Ben Carter, arriving at minute 28, has the longest wait they leave, 15 minutes, and 18 of the 27 tickets do not wait.

## Layout

```
src/Ticket.h            the record
src/Ticket.cpp
src/TicketQueue.h       circular array
src/TicketQueue.cpp
src/ActionStack.h       undo stack
src/ActionStack.cpp
src/HelpDesk.h          commands on the two structures
src/HelpDesk.cpp
src/TicketFile.h        CSV load and save
src/TicketFile.cpp
src/Simulate.h          1 agent and 2 agents
src/Simulate.cpp
src/main.cpp            prompt, --test, --simulate
data/day.csv            27 tickets, minute 0 through minute 450
docs/pseudocode.md      enqueue, cancel, undo, simulate
```

`./helpdesk --test` covers an empty queue and stack, a single record, a full structure, a circular wrap, cancel at the front, middle, and rear, three undos that restore the line and the next id, save/load (including a comma and a quote in a name), a load that fails and leaves the desk alone, and the waits above. The last run reported `All checks passed (314)`.
