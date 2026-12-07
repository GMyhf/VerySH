"""Compare validated VerySH workloads with Python and optimized C++."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import platform
import shutil
import statistics
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
WORKLOADS = {
    "for_loop": 200_000,
    "while_loop": 200_000,
    "function_calls": 100_000,
    "map_read_write": 2_000,
    "map_remove": 500,
}


def verysh_source(name, n):
    prefix = 'Prefix\nDo Call Load ( & "io" )\nVar Int Started Call TickMs ()\n'
    if name == "for_loop":
        body = f'''Var Int Sum 0
For Int I From 0 To {n} ( Assign Sum + Sum % I 17 )
Do Call EchoLine ( $ Sum )'''
    elif name == "while_loop":
        body = f'''Var Int I 0
Var Int Sum 0
While < I {n} (
    Assign Sum + Sum % I 17
    Assign I + I 1
)
Do Call EchoLine ( $ Sum )'''
    elif name == "function_calls":
        body = f'''Def Int Step ( Int X ) ( Return + % X 17 1 )
Var Int Sum 0
For Int I From 0 To {n} ( Assign Sum + Sum Call Step ( I ) )
Do Call EchoLine ( $ Sum )'''
    elif name == "map_read_write":
        body = f'''Var Map M Map ()
For Int I From 0 To {n} ( Do MapSet M + & "key" $ I I )
Var Int Sum 0
For Int I From 0 To {n} ( Assign Sum + Sum MapGet M + & "key" $ I )
For Int I From 0 To {n} ( Do MapSet M + & "key" $ I * I 2 )
Var Int Updated 0
For Int I From 0 To {n} ( Assign Updated + Updated MapGet M + & "key" $ I )
Var Int Present 0
For Int I From 0 To {n} ( If MapHas M + & "key" $ I ( Assign Present + Present 1 ) () )
Do Call EchoLine ( $ Sum )
Do Call EchoLine ( $ Updated )
Do Call EchoLine ( $ Present )
Do Call EchoLine ( $ MapSize M )'''
    elif name == "map_remove":
        body = f'''Var Map M Map ()
For Int I From 0 To {n} ( Do MapSet M + & "key" $ I I )
Var Int Removed 0
For Int I From 0 To {n} ( If MapRemove M + & "key" $ I ( Assign Removed + Removed 1 ) () )
Do Call EchoLine ( $ Removed )
Do Call EchoLine ( $ MapSize M )'''
    else:
        raise ValueError(name)
    return prefix + body + '\nDo Call EchoLine ( $ - Call TickMs () Started )\n'


def python_source(name, n):
    if name == "for_loop":
        body = f"total = 0\nfor i in range({n}):\n    total += i % 17\nresults = [total]"
    elif name == "while_loop":
        body = f"total = 0\ni = 0\nwhile i < {n}:\n    total += i % 17\n    i += 1\nresults = [total]"
    elif name == "function_calls":
        body = f"def step(x):\n    return x % 17 + 1\ntotal = 0\nfor i in range({n}):\n    total += step(i)\nresults = [total]"
    elif name == "map_read_write":
        body = f"m = {{}}\nfor i in range({n}):\n    m['key' + str(i)] = i\ntotal = 0\nfor i in range({n}):\n    total += m['key' + str(i)]\nfor i in range({n}):\n    m['key' + str(i)] = i * 2\nupdated = 0\nfor i in range({n}):\n    updated += m['key' + str(i)]\npresent = 0\nfor i in range({n}):\n    if 'key' + str(i) in m:\n        present += 1\nresults = [total, updated, present, len(m)]"
    elif name == "map_remove":
        body = f"m = {{}}\nfor i in range({n}):\n    m['key' + str(i)] = i\nremoved = 0\nfor i in range({n}):\n    if m.pop('key' + str(i), None) is not None:\n        removed += 1\nresults = [removed, len(m)]"
    else:
        raise ValueError(name)
    return "from time import perf_counter_ns\nstarted = perf_counter_ns()\n" + body + "\nelapsed = (perf_counter_ns() - started) / 1e6\nprint(*results, sep='\\n')\nprint(elapsed)\n"


def cpp_source(n):
    return r'''#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
using Clock = std::chrono::steady_clock;
#if defined(_MSC_VER)
__declspec(noinline)
#else
__attribute__((noinline))
#endif
std::int64_t step(std::int64_t x) { return x % 17 + 1; }
template <typename F>
void run(F body) {
    auto started = Clock::now();
    std::vector<std::int64_t> results = body();
    double elapsed = std::chrono::duration<double, std::milli>(Clock::now() - started).count();
    for (auto value : results) std::cout << value << '\n';
    std::cout << elapsed << '\n';
}
int main(int argc, char** argv) {
    if (argc != 3) return 2;
    std::string name = argv[1];
    std::int64_t n = std::stoll(argv[2]);
    if (name == "for_loop") run([=] {
        std::int64_t total = 0;
        for (std::int64_t i = 0; i < n; ++i) total += i % 17;
        return std::vector<std::int64_t>{total};
    });
    else if (name == "while_loop") run([=] {
        std::int64_t total = 0, i = 0;
        while (i < n) { total += i % 17; ++i; }
        return std::vector<std::int64_t>{total};
    });
    else if (name == "function_calls") run([=] {
        std::int64_t total = 0;
        for (std::int64_t i = 0; i < n; ++i) total += step(i);
        return std::vector<std::int64_t>{total};
    });
    else if (name == "map_read_write") run([=] {
        std::unordered_map<std::string, std::int64_t> m;
        for (std::int64_t i = 0; i < n; ++i) m["key" + std::to_string(i)] = i;
        std::int64_t total = 0;
        for (std::int64_t i = 0; i < n; ++i) total += m["key" + std::to_string(i)];
        for (std::int64_t i = 0; i < n; ++i) m["key" + std::to_string(i)] = i * 2;
        std::int64_t updated = 0;
        for (std::int64_t i = 0; i < n; ++i) updated += m["key" + std::to_string(i)];
        std::int64_t present = 0;
        for (std::int64_t i = 0; i < n; ++i) present += m.contains("key" + std::to_string(i));
        return std::vector<std::int64_t>{total, updated, present, static_cast<std::int64_t>(m.size())};
    });
    else if (name == "map_remove") run([=] {
        std::unordered_map<std::string, std::int64_t> m;
        for (std::int64_t i = 0; i < n; ++i) m["key" + std::to_string(i)] = i;
        std::int64_t removed = 0;
        for (std::int64_t i = 0; i < n; ++i) removed += static_cast<std::int64_t>(m.erase("key" + std::to_string(i)));
        return std::vector<std::int64_t>{removed, static_cast<std::int64_t>(m.size())};
    });
    else return 3;
    return 0;
}
'''


def expected(name, n):
    if name in ("for_loop", "while_loop"):
        return [sum(i % 17 for i in range(n))]
    if name == "function_calls":
        return [sum(i % 17 + 1 for i in range(n))]
    if name == "map_read_write":
        return [n * (n - 1) // 2, n * (n - 1), n, n]
    if name == "map_remove":
        return [n, 0]
    raise ValueError(name)


def discover_cmake(explicit):
    if explicit:
        return explicit
    found = shutil.which("cmake")
    if found:
        return found
    cache = ROOT / ".cache/cmake-x64/CMakeCache.txt"
    if cache.exists():
        for line in cache.read_text(encoding="utf8").splitlines():
            if line.startswith("CMAKE_COMMAND:INTERNAL="):
                return line.split("=", 1)[1]
    raise RuntimeError("CMake is required for the C++ benchmark; pass --cmake")


def build_cpp(work, cmake):
    folder = work / "cpp"
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "benchmark.cpp").write_text(cpp_source(0), encoding="utf8")
    (folder / "CMakeLists.txt").write_text(
        "cmake_minimum_required(VERSION 3.22)\nproject(VeryShBenchmark LANGUAGES CXX)\n"
        "set(CMAKE_CXX_STANDARD 20)\nset(CMAKE_CXX_STANDARD_REQUIRED ON)\n"
        "add_executable(vsh_benchmark benchmark.cpp)\n", encoding="utf8")
    build = folder / "build"
    configure = [cmake, "-S", str(folder), "-B", str(build)]
    if os.name == "nt":
        configure += ["-G", "Visual Studio 17 2022", "-A", "x64"]
    subprocess.run(configure, cwd=ROOT, check=True, capture_output=True, text=True,
                   encoding="utf8", errors="replace")
    subprocess.run([cmake, "--build", str(build), "--config", "Release"], cwd=ROOT,
                   check=True, capture_output=True, text=True, encoding="utf8", errors="replace")
    return build / ("Release/vsh_benchmark.exe" if os.name == "nt" else "vsh_benchmark")


def measure(command, cwd, count, timeout):
    process = subprocess.run([str(x) for x in command], cwd=cwd, capture_output=True,
                             text=True, encoding="utf8", timeout=timeout)
    if process.returncode or process.stderr:
        raise RuntimeError(f"Command failed: {command}\n{process.stdout}\n{process.stderr}")
    lines = process.stdout.replace("\r\n", "\n").strip().split("\n")
    values = [int(line) for line in lines[:-1]]
    body_ms = float(lines[-1])
    if values != count:
        raise AssertionError(f"Incorrect result for {command}: {values} != {count}")
    return body_ms


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--verysh", type=Path, default=ROOT / ".cache/cmake-x64/bin/vwtcc.exe")
    parser.add_argument("--label", default="current")
    parser.add_argument("--runs", type=int, default=5)
    parser.add_argument("--scale", type=float, default=1.0)
    parser.add_argument("--suite", choices=["all", "core", "map"], default="all")
    parser.add_argument("--cmake", default="")
    parser.add_argument("--timeout", type=float, default=120)
    parser.add_argument("--output", type=Path)
    args = parser.parse_args()
    if args.runs < 3 or args.scale <= 0:
        parser.error("--runs must be at least 3 and --scale must be positive")
    selected = list(WORKLOADS)
    if args.suite == "core":
        selected = selected[:3]
    elif args.suite == "map":
        selected = selected[3:]
    work = ROOT / ".cache/benchmarks" / args.label
    work.mkdir(parents=True, exist_ok=True)
    cmake = discover_cmake(args.cmake)
    cpp = build_cpp(work, cmake)
    verysh = args.verysh.resolve()
    report = {
        "label": args.label,
        "platform": platform.platform(),
        "processor": platform.processor(),
        "python": sys.version,
        "verysh": str(verysh),
        "verysh_sha256": hashlib.sha256(verysh.read_bytes()).hexdigest(),
        "runs": args.runs,
        "scale": args.scale,
        "method": "Median process wall time and language-reported body time; identical validated outputs; C++ Release, noinline function workload.",
        "workloads": {},
    }
    for name in selected:
        n = max(1, round(WORKLOADS[name] * args.scale))
        expected_values = expected(name, n)
        script = work / f"{name}.verysh"
        script.write_text(verysh_source(name, n), encoding="utf8")
        py_script = work / f"{name}.py"
        py_script.write_text(python_source(name, n), encoding="utf8")
        commands = {
            "verysh": [verysh, script],
            "python": [sys.executable, py_script],
            "cpp": [cpp, name, n],
        }
        entry = {"iterations": n, "expected": expected_values, "languages": {}}
        for language, command in commands.items():
            samples = []
            for _ in range(args.runs):
                started = time.perf_counter()
                body_ms = measure(command, ROOT, expected_values, args.timeout)
                wall_ms = (time.perf_counter() - started) * 1000
                samples.append({"body_ms": body_ms, "wall_ms": wall_ms})
            entry["languages"][language] = {
                "samples": samples,
                "median_body_ms": statistics.median(x["body_ms"] for x in samples),
                "median_wall_ms": statistics.median(x["wall_ms"] for x in samples),
            }
            print(f"{args.label} {name} {language}: "
                  f"body {entry['languages'][language]['median_body_ms']:.3f} ms, "
                  f"wall {entry['languages'][language]['median_wall_ms']:.3f} ms", flush=True)
        report["workloads"][name] = entry
    destination = args.output or (work / "results.json")
    destination.parent.mkdir(parents=True, exist_ok=True)
    destination.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf8")
    print(destination)


if __name__ == "__main__":
    main()
