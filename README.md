# MAKE
```
make help

make
./bin/app [filename_1] [filename_2] ... [filename_N] 
```

# ADVANCED KERNEL DEMOS

```
race 1
./bin/app ./programs/race_demo.moc -ou

semaphore 1 (race 1 fix)
./bin/app ./programs/sem1_demo.moc -ou

both 
./bin/app ./programs/race_demo.moc ./programs/sem1_demo.moc -u