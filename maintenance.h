#pragma once

bool maintenanceActive();  // prevent sleep only while accepting an OTA upload
void maintenanceShow();
void maintenanceUpdate();
void maintenanceTouch(int x, int y);
bool maintenancePress(int x, int y);  // true returns to dashboard
