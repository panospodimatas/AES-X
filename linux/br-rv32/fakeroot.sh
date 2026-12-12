#!/bin/sh
chown -R 1000:1000 "$1/home/panos"    # (users.txt: panos is 1000)
chmod 700 "$1/home/panos/.ssh" "$1/root/.ssh"
chmod 600 "$1/home/panos/.ssh/authorized_keys" "$1/root/.ssh/authorized_keys"
