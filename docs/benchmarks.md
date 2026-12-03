# Python NumPy batch benchmark

Both Python batch APIs start with the same preloaded NumPy columns. Each model
uses its seven station fixtures repeated 5,000 times, for 35,000 rows per
batch. [Station fixtures](../tests/station.csv)

The record timing includes building `Input` objects from the columns and
returning `Result` objects. The NumPy timing includes packing the columns and
returning a structured array. Both paths make one call to the same C batch
function. Status and all four temperature fields matched bit for bit on every
row.

Times are medians of nine runs per path and model, with the paths alternated
after checking parity. The process ran on CPU 0 of an Intel Core i9-13900HK on
Linux with CPython 3.14.7, NumPy 2.5.5, and a GCC 15.2.0 build.

| Model | Record API | NumPy API | Speedup |
| --- | ---: | ---: | ---: |
| RCCD167L | 122.97 ms | 10.79 ms | 11.39× |
| RCCD207 | 120.22 ms | 10.82 ms | 11.11× |
| RCC-NWS | 119.65 ms | 10.52 ms | 11.38× |
