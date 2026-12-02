# CS452 - Virtual Memory Page Replacement Policies

C++17 instruction-page replacement simulator for x86 Linux. Build with `make` and run `./vmtrace -p lru -n 30 ls -l -a`. Default policy is FIFO, default allocation is 10. `-v` prints all instruction addresses; `-q` prints only the simulator summary (target output is not suppressed). Options precede the target command. LFU uses resident counts with FIFO tie-breaking.

## Build and test

```sh
sudo apt install build-essential cmake python3-matplotlib python3-reportlab
make
make test
cmake -S . -B build
cmake --build build
ctest --test-dir build
```

## Experiments

Run `python3 experiment.py` after building. It captures a live verbose trace for each of `/bin/true` and `/bin/echo hello` and replays it through the same C++ policy classes using `replay`. The CSVs and PDF are regenerated. Results vary by Linux libraries and environment. Only instruction addresses are traced; multi-threaded or forked descendants are not followed. Signal-heavy targets may require more advanced tracing logic. The project uses a standalone implementation rather than copying the instructor's starter files.

The assignment is at https://dulimarta-teaching.netlify.app/cs452/p2-vm-policies.html.
