/*
 * This file is part of Pure Maps.
 *
 * SPDX-FileCopyrightText: 2020 Rinigus https://github.com/rinigus
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#include "commander.h"

Commander *Commander::s_instance = nullptr;

Commander::Commander()
{

}

void Commander::reportRoute(bool success, QString reason)
{
  if (success) emit routeReady();
  else emit routeFailed(reason);
}

bool Commander::handlesClearRoute() const
{
  return receivers(SIGNAL(clearRoute())) > 0;
}

Commander* Commander::instance()
{
  if (!s_instance) s_instance = new Commander();
  return s_instance;
}
