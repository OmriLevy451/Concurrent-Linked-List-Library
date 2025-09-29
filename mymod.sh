#!/bin/bash

TARGET_DIR="$1"

# העתקת קבצים
cp mymod.c $TARGET_DIR
cp Makefile $TARGET_DIR

# כניסה לתיקייה והידור
cd $TARGET_DIR
make
sudo insmod mymod.ko sysnr=__NR_close msg="My message: "

# מחיקת קבצים זמניים והעתקים
make clean
rm -f mymod.c Makefile
