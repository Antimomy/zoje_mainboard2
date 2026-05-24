# CLAUDE.md — Coding Directory Guide

This file provides coding-related guidance for agents. All CLAUDE.md files in this repo must be written in English.

## Skills

The `skills/` subdirectory contains project-specific skills:

- `skills/embedded-keil-jlink-debug/` — Automates Keil build, J-Link flash, and RTT log monitoring. Read `skills/embedded-keil-jlink-debug/SKILL.md` for full workflow before any build/flash/debug task.

## Code Style

All `.c` and `.h` files must follow `Doc/5.coding/Code style.md`.

## Triggers

When the user asks to build, flash, download firmware, or monitor RTT logs, read the skill SKILL.md first and invoke its scripts as documented.
