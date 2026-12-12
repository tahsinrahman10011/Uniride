UniRide - University Bus Management (3 terminals: Admin, Bus Manager, Student)

BUILD (one time)
    Linux / Mac :  sh build.sh
    Windows     :  build.bat
  or by hand:
    gcc admin.c -o admin
    gcc manager.c -o manager
    gcc student.c -o student

RUN  (open 3 terminals / cmd windows, all INSIDE THIS FOLDER)
    terminal 1:  ./admin      (Windows: admin)
    terminal 2:  ./manager    (Windows: manager)
    terminal 3:  ./student    (Windows: student)
  You can open more student terminals with different student IDs.
  All of them read and write the same .txt files, so a change in one terminal
  shows up in the others (the menus re-read the files every time).

LOGIN
    Admin    : admin123
    Manager  : 1234
    Student  : any ID number
  (change the passwords in config.txt)

DATA FILES (plain text, all information lives here)
    config.txt    passwords, bus speed, wait time at stops, simulation speed
    stops.txt     line 1 = number of stops, then one stop name per line
    roads.txt     line 1 = number of roads, then "stopA stopB km" per line (stop numbers start at 0)
    buses.txt     line 1 = number of buses, then "id name seats booked onRoute parkedStop startTime"
                  (startTime 0 = not running)
    requests.txt  line 1 = number of requests, then "student bus stop seat status"
                  (status 0 pending, 1 approved, 2 rejected)
  Delete nothing; to reset, put back the original files from the zip.
  Edit the files only when all programs are closed.

TRY THIS DEMO
    1. Student  : Request Booking (bus 1, any stop)
    2. Manager  : Handle Seat Requests -> Approve
    3. Manager  : Start / Stop Bus Trip -> start Bus-A
    4. Student  : My Status and Bus Location (see the bus and the arrival time)
    5. Student  : Live Bus Map (the bus moves on its own)
    6. Admin    : the top line shows how many buses are running

FEATURES
    Admin   : View Route (Dijkstra), List Buses, Add Bus, Assign Bus to Route,
              Add Stop, Add / Change / Remove Road
    Manager : Handle Seat Requests (queue, oldest first, approve gives a seat),
              Start / Stop Bus Trip, Bus List, Live Bus Map
    Student : Search Buses and Seats, Request Booking, My Status + Bus Location + arrival time,
              Live Bus Map

ALGORITHMS (all in uniride.h unless noted)
    Graph + Dijkstra : loadRoads(), dijkstra(), buildCycle(); admin.c viewRoute()
    Merge Sort       : mergeSort() -> showRouteBuses() (most free seats first)
    Binary Search    : findBus()
    Queue (FIFO)     : queue[] built from requests.txt -> manager.c handleRequests()
    Arrays + structs : Bus, Request

BUS LOCATION SIMULATION (instead of GPS)
    The manager only presses Start Trip. The bus then runs back and forth on its own:
    stop 0 -> 1 -> ... -> last -> ... -> 1 -> 0 -> repeat.
    We never store where the bus is, only when the trip started. The position is
    calculated from the clock (locate() in uniride.h), so it keeps moving even if a
    program is closed. Road distance comes from Dijkstra, time = km / speed, and the bus
    waits at each stop. Change speed_kmh, stop_wait_min, sim_min_per_sec in config.txt.

NOTES
    - Adding a stop or road needs all bus trips stopped first (otherwise running buses would jump).
    - A trip can only start when every stop is connected by roads.
    - Stops are visited in the order of stops.txt (the order you add them).
