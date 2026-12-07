# OVERVIEW 
```
Main Project overview
https://docs.google.com/document/d/1C5CvpikmpipVwDvCSlDlpA_WuWbErGzaszGxpoFbrLs/edit?tab=t.0

Dispatcher, Thread Creation, and Semaphore Design
https://docs.google.com/document/d/1-3zrQw7qNd6wBSB9-IzQTMnyKZgnLOa1i-nuSRBlcmk/edit?usp=sharing

Tasks, Scheduler and Terminated Design
https://docs.google.com/document/d/1AV116_-gADGjBNAyl6E2PKW0_eaZBMwP_8tOP0-3uTc/edit?usp=sharing

```
# MAKE
```
make help

make
./bin/app [filename_1] [filename_2] ... [filename_N] 
```
# NO KERNEL DEMOS

# BASIC KERNEL DEMOS

# ADVANCED KERNEL DEMOS

```
race 1
./bin/app ./programs/race_demo.moc -ou

semaphore 1 (race 1 fix)
./bin/app ./programs/sem1_demo.moc -ou

both 
./bin/app ./programs/race_demo.moc ./programs/sem1_demo.moc -u