# Contributing

Thanks for helping build My Video Downloader.

## Ground rules

* This is a **clean-room** project: do not paste or link proprietary source,
  assets, solver scripts, models or configuration from 4kdownload.com /
  OpenMedia. Re-implement from documented behaviour.
* Keep the code cross-platform (Windows/macOS/Linux).
* MIT-licensed contributions only; third-party code must have a compatible
  licence and be listed in `THIRD_PARTY_NOTICES`.

## Development

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

## Pull requests

* One logical change per PR.
* Fill in the PR template; add tests where relevant.
* CI must pass on all three platforms.
