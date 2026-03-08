#!/usr/bin/env bash

bitmaps=$(ls *.bitmap)

for bitmap in $bitmaps
do
	xxd -i $bitmap > "main/${bitmap%.*}_bitmap.h"
done
