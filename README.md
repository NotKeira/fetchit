# FetchIt

FetchIt displays system and hardware information in the terminal.

## Release builds

| System | Architecture |
| --- | --- |
| Debian 11, 12 and 13 | amd64 |
| Ubuntu 20.04 LTS and 22.04 LTS | amd64 |
| Ubuntu 24.04 LTS | amd64, arm64 |
| Windows | x64, x86 |

## Installation

Download the package for your architecture from [GitHub Releases](https://github.com/NotKeira/fetchit/releases).
On Debian or Ubuntu, install the downloaded file from its directory. For example, for 1.4.2:

```bash
sudo apt install "./fetchit_1.4.2-1_$(dpkg --print-architecture).deb"
```

## Building from source

### Prerequisites

#### Windows

Use a Visual Studio Developer Command Prompt with the MSVC C++ build tools.

#### Linux

- GCC compiler
- Make and binutils

### Build

#### Windows

```bat
:: Clone the repository
git clone https://github.com/NotKeira/fetchit.git

:: Navigate to the directory
cd fetchit

:: Build the project
nmake /nologo /f Makefile.vc
```

#### Linux

```bash
# Clone the repository
git clone https://github.com/NotKeira/fetchit.git

# Navigate to the directory
cd fetchit

# You can build the project...
make

# ...or install it to your system
sudo make install
```

## Usage

```bash
fetchit --help
fetchit --version
fetchit --config
fetchit config --read
fetchit --pods
fetchit --cache
fetchit --cached
fetchit --config ./fetchit.conf
```

Running `fetchit` displays live information. Use `--cache` to replace the saved
report and `--cached` to replay it, including the values and layout at capture
time. The snapshot is stored in `.fetchit-cache` in your home directory.

Use `fetchit --config` to edit your settings. FetchIt tries Vim first, then Nano,
and creates a starter file on the first edit. Use `fetchit config --read` to print
the file (or the defaults before the first edit), `config --check` to validate it
and `config --path` to print its location. Use `cache --path` to locate the saved
report or `cache --read` to display it.

FetchIt reads `.fetchitrc` in your home directory by default. Use `--config`
to select another file. Windows uses the user profile directory for both files.
Set any of `system`, `cpu`, `gpu`, `memory` or `storage` to `false` to hide that
section. All five are enabled by default. Linux hides kubelet pod mounts by
default. Set `pods=true` or pass `--pods` to show their count in one row. Use
`--pod-mounts` for individual paths and filesystem usage.

```ini
# ~/.fetchitrc
gpu=false
pods=true
```

![example](assets/demo.png)

## Features

- System information display
- Lightweight and fast execution
- Customizable output format

## Contributing

1. Fork the repository on GitHub and clone your fork.
2. Create your feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'feat(cli): add a report option'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.
