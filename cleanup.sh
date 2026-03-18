#!/usr/bin/env bash

tr -d '\000-\010\013\014\016-\037' < $1 > .tmp.xml
mv .tmp.xml $1
