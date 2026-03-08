#!/usr/bin/env bash

bitmaps=$(ls bitmps)

for bitmap in $bitmaps
do
	xxd -i $bitmap > "main/${bitmap%.*}_bitmap.h"
done
