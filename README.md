# C++ Limit Order Book

A single-stock terminal matching engine written in C++17. The demo submits hard-coded limit orders one at a time. Prices are integer ticks and quantities are shares.

## Build and run on Windows

Open the project folder in VS Code and start a PowerShell terminal. The commands use the MSYS2 UCRT64 version of `g++`. Run `g++ --version` to check that it is available in your terminal.

```powershell
$buildDir = Join-Path $env:TEMP 'cpp-limit-order-book'
New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
$orderBookExe = Join-Path $buildDir 'orderbook.exe'
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o $orderBookExe
if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
```

The executable goes in the Windows temp folder so the build works from a OneDrive project folder.

Run the demo in the same terminal.

```powershell
& $orderBookExe
```

B1 buys 3 shares from S3 at 100, 5 from S1 at 101, and 2 from S2 at 101. S2 remains as a sell for 2 shares at 101. The demo reports S9 as missing, then cancels S2 and shows an empty book.

## Run the tests

```powershell
& $orderBookExe --test
```

A successful run prints `15/15 checks passed`. A failed check prints its name and the program exits with code 1. The tests cover exact and partial fills, noncrossing prices, a missing opposite side, price-time priority, cancellations, validation, and ID reuse.

## Matching rules

- The highest bid and lowest ask have priority. At equal prices, the earliest resting order wins.
- Each trade executes at the resting order's price for the smaller remaining quantity. Fully filled orders leave the book, and any unfilled incoming quantity joins it.
- A submission needs a nonempty ID, a side of `Buy` or `Sell`, a positive price, and a positive quantity. Duplicate resting IDs are rejected across both sides. An ID becomes available again after a full fill or cancellation.

`main.cpp` keeps resting orders in a vector in arrival order. Each fill scans that vector for the best opposite-side order. Both the demo and tests call the same submission and cancellation functions.

## Development notes

I built this as my first standalone C++ project to learn how a limit-order book works and practice explaining, debugging, and modifying the code.

I wrote and tested the first versions of order selection, matching, quantity updates, and cancellation by ID. I also worked out the expected trades and book contents for the regression tests. Along the way, I learned how strict price comparisons preserve arrival order at equal prices, why a fill uses the resting order's price, and how C++ references let me update a stored order directly. I also learned why erasing a vector element can invalidate references and shift indices.

I used AI assistance for Windows build setup, code review and debugging, sample code for the multi-fill loop and validation, and consolidating the buy and sell paths. AI also helped automate the tests, format the demo output, and write the documentation.
