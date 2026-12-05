#!/bin/sh
git fetch upstream --prune
git push origin "refs/remotes/upstream/*:refs/heads/*" --tags

