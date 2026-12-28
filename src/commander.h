/*
 * This file is part of Pure Maps.
 *
 * SPDX-FileCopyrightText: 2020 Rinigus https://github.com/rinigus
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 */

#ifndef COMMANDER_H
#define COMMANDER_H

#include <QObject>
#include <QString>

class Commander: public QObject
{
  Q_OBJECT

public:
  Commander();

signals:
  void search(QString searchString);
  void showPoi(QString title, double latitude, double longitude);
  // Route to the given destination; start navigation once routed if start is set.
  // The outcome comes back through reportRoute.
  void navigate(QString title, double latitude, double longitude, bool start);

  // Clear the route as the Clear button does, saved route included.
  void clearRoute();

  void routeReady();
  void routeFailed(QString reason);

public:
  // Called from QML with the outcome of a navigate request.
  Q_INVOKABLE void reportRoute(bool success, QString reason);

  // Whether anything (the QML app) handles clearRoute.
  bool handlesClearRoute() const;

public:
  static Commander* instance();

private:

  static Commander *s_instance;
};

#endif // COMMANDER_H
