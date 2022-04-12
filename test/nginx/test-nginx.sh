#!/bin/bash
nginx -p `realpath ./` -c test.conf
