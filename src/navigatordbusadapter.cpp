#include "navigatordbusadapter.h"

#include "commander.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QMetaProperty>
#include <QVariantMap>
#include <QGeoCoordinate>

NavigatorDBusAdapter::NavigatorDBusAdapter(Navigator *navigator):
  QDBusAbstractAdaptor(navigator),
  m(navigator)
{
  assert(m!= nullptr);
  qDBusRegisterMetaType<QList<QList<double>>>();
  setAutoRelaySignals(true);
  update();

  connect(m, &Navigator::routeChanged, this, &NavigatorDBusAdapter::update);
  connect(Commander::instance(), &Commander::routeReady, this, &NavigatorDBusAdapter::RouteReady);
  connect(Commander::instance(), &Commander::routeFailed, this, &NavigatorDBusAdapter::RouteFailed);

  // Emit the standard PropertiesChanged signal alongside the ...Changed ones,
  // so generic D-Bus clients can follow the properties.
  m_propertiesTimer.setSingleShot(true);
  m_propertiesTimer.setInterval(0);
  connect(&m_propertiesTimer, &QTimer::timeout, this, &NavigatorDBusAdapter::emitPropertiesChanged);
  const QMetaObject *mo = metaObject();
  const int slot = mo->indexOfSlot("onPropertyNotify()");
  for (int i = mo->propertyOffset(); i < mo->propertyCount(); ++i)
    {
      const QMetaProperty p = mo->property(i);
      if (!p.hasNotifySignal()) continue;
      m_notifyToProperty.insert(p.notifySignalIndex(), QByteArray(p.name()));
      QMetaObject::connect(this, p.notifySignalIndex(), this, slot);
    }
}

QList<QList<double>> NavigatorDBusAdapter::route() const
{
  const QVariantList points = m->route();
  QList<QList<double>> route;
  route.reserve(points.size());
  for (const QVariant &point : points)
    {
      const QGeoCoordinate c = point.value<QGeoCoordinate>();
      if (!c.isValid())
        continue;
      route.append(QList<double>() << c.latitude() << c.longitude());
    }
  return route;
}

void NavigatorDBusAdapter::update()
{
  bool hr = (m->route().length() > 0);
  if (hr != m_hasRoute)
    {
      m_hasRoute = hr;
      emit hasRouteChanged();
    }
}

void NavigatorDBusAdapter::Clear()
{
  // QML clears the route and also empties the saved route, so that a
  // cleared route does not come back on the next start. Without a QML
  // handler (no app window yet) fall back to the navigator alone.
  if (Commander::instance()->handlesClearRoute())
    emit Commander::instance()->clearRoute();
  else
    m->clearRoute();
}

bool NavigatorDBusAdapter::Start()
{
  if (!m_hasRoute || running())
    return false;
  m->setRunning(true);
  return true;
}

void NavigatorDBusAdapter::Stop()
{
  if (!m_hasRoute || !running())
    return;
  m->setRunning(false);
}

void NavigatorDBusAdapter::Navigate(QString title, double latitude, double longitude, bool start)
{
  emit Commander::instance()->navigate(title, latitude, longitude, start);
}

void NavigatorDBusAdapter::onPropertyNotify()
{
  const QByteArray name = m_notifyToProperty.value(senderSignalIndex());
  if (name.isEmpty()) return;
  m_changedProperties.insert(name);
  if (!m_propertiesTimer.isActive()) m_propertiesTimer.start();
}

void NavigatorDBusAdapter::emitPropertiesChanged()
{
  if (m_changedProperties.isEmpty()) return;
  QVariantMap changed;
  for (const QByteArray &name : m_changedProperties)
    changed.insert(QString::fromLatin1(name), property(name.constData()));
  m_changedProperties.clear();

  QDBusMessage message = QDBusMessage::createSignal(DBUS_PATH_NAVIGATOR,
                                                    QStringLiteral("org.freedesktop.DBus.Properties"),
                                                    QStringLiteral("PropertiesChanged"));
  message << QStringLiteral(DBUS_INTERFACE_NAVIGATOR) << changed << QStringList();
  QDBusConnection::sessionBus().send(message);
}
