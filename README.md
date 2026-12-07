# MOC Kernel Simulator

A step-through simulator for `.moc` programs, with an optional kernel that adds a scheduler, threads, and semaphores.

## Documentation

| Document | Link |
|---|---|
| Main project overview | [Google Doc](https://docs.google.com/document/d/1C5CvpikmpipVwDvCSlDlpA_WuWbErGzaszGxpoFbrLs/edit?tab=t.0) |
| Additional notes | [Google Doc](https://docs.google.com/document/d/10uOEVxrKOJLBtjW_cljCZa9jQyz8-a6kiw7aloaNiXI/edit?usp=sharing) |
| Dispatcher, thread creation, and semaphore design | [Google Doc](https://docs.google.com/document/d/1-3zrQw7qNd6wBSB9-IzQTMnyKZgnLOa1i-nuSRBlcmk/edit?usp=sharing) |
| Tasks, scheduler, and terminated design | [Google Doc](https://docs.google.com/document/d/1AV116_-gADGjBNAyl6E2PKW0_eaZBMwP_8tOP0-3uTc/edit?usp=sharing) |
| Old planning doc (archived) | [Google Doc](https://docs.google.com/document/d/12ZTE1-H6sizrvVhzTNqwpxg6f7l2L1CtX2SVPclWEUY/edit?tab=t.0) |

## Build

```bash
make          # build ./bin/app
make test     # run the test suite
```

## Usage

```bash
./bin/app [options] <file>...
```

| Short | Long | Effect |
|---|---|---|
| `-c` | `--disable-code-view` | Hide the code view |
| `-d` | `--disable-data-view` | Hide the data view |
| `-u` | `--disable-unused-view` | Hide the unused memory view |
| `-s` | `--disable-stack-view` | Hide the stack view |
| `-o` | `--disable-other-view` | Hide the other view |
| `-N` | `--disable-kernel` | Run without the kernel |

Short flags can be combined, e.g. `-Nou`.

### Controls while running

| Key | Action |
|---|---|
| `Enter` | Run the next step |
| `e` + `Enter` | Exit |

## Demos

### Without the kernel

```bash
./bin/app ./programs/traced.moc -N
./bin/app ./programs/traced.moc -Nou
./bin/app ./programs/random/asm1.moc -Nou
```

### Basic kernel demos

```bash
# Single program
./bin/app ./programs/random/asm1.moc -ou

# Three copies of the same program scheduled together
./bin/app ./programs/random/asm1.moc ./programs/random/asm1.moc ./programs/random/asm1.moc
```

### Advanced kernel demos

| Demo | Command |
|---|---|
| Race condition | `./bin/app ./programs/demos/race_demo.moc -ou` |
| Semaphore (fixes the race) | `./bin/app ./programs/demos/sem1_demo.moc -ou` |
| Race and semaphore together | `./bin/app ./programs/demos/race_demo.moc ./programs/demos/sem1_demo.moc -u` |
| Wait | `./bin/app ./programs/demos/wait_demo.moc -ou` |
| Deadlock | `./bin/app ./programs/demos/deadlock_demo.moc -ou` |