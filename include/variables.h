#ifndef VARIABLES_H
#define VARIABLES_H

/*****************************************************************************************
* Device State Management
*****************************************************************************************/
enum DeviceState {
  START,
  IDLE,
  UNLOCKING,
  ACTIVE,
  LOCKING,
  RETURNED,
  ERROR
};

#endif // VARIABLES_H
