#pragma once

#include <qobject.h>
#include <qproperty.h>
#include <qqmlintegration.h>
#include <qqmlparserstatus.h>
#include <sys/types.h>

#include "../../core/doc.hpp"
#include "../../core/model.hpp"
#include "flow.hpp"

// The reserved identifier is exactly the struct I mean.
using PolkitIdentity = struct _PolkitIdentity; // NOLINT(bugprone-reserved-identifier)
using QsPolkitAgent = struct _QsPolkitAgent;

namespace qs::service::polkit {

struct AuthRequest;
class Session;
class Identity;
class AuthFlow;
class PolkitAgentImpl;

//! An authentication request that is waiting for earlier requests to finish.
class QueuedAuthRequest: public QObject {
	Q_OBJECT;
	QML_NAMED_ELEMENT(QueuedAuthRequest);
	QML_UNCREATABLE("QueuedAuthRequest can only be obtained from PolkitAgent.queue.");
	Q_DISABLE_COPY_MOVE(QueuedAuthRequest);

	/// The main message to present to the user.
	Q_PROPERTY(QString message READ message CONSTANT);
	/// The icon name of the request, which may be empty. See @@AuthFlow.iconName.
	Q_PROPERTY(QString iconName READ iconName CONSTANT);
	/// The machine-readable ID of the action being authorized.
	Q_PROPERTY(QString actionId READ actionId CONSTANT);
	/// A cookie that identifies this authentication request.
	Q_PROPERTY(QString cookie READ cookie CONSTANT);

public:
	// Takes ownership of the request until @@take() is called.
	explicit QueuedAuthRequest(AuthRequest* request, PolkitAgentImpl* impl);
	~QueuedAuthRequest() override;

	/// Deny this request without ever presenting it. The requesting application
	/// sees the authorization fail as cancelled.
	///
	/// Does nothing if the request has already left the queue.
	Q_INVOKABLE void deny();

	/// Release the underlying request to the caller.
	[[nodiscard]] AuthRequest* take();
	[[nodiscard]] AuthRequest* request() const { return this->mRequest; }

	[[nodiscard]] QString message() const { return this->mMessage; }
	[[nodiscard]] QString iconName() const { return this->mIconName; }
	[[nodiscard]] QString actionId() const { return this->mActionId; }
	[[nodiscard]] QString cookie() const { return this->mCookie; }

private:
	AuthRequest* mRequest;
	PolkitAgentImpl* mImpl;
	QString mMessage;
	QString mIconName;
	QString mActionId;
	QString mCookie;
};

//! Contains interface to instantiate a PolKit agent listener.
class PolkitAgent
    : public QObject
    , public QQmlParserStatus {
	Q_OBJECT;
	QML_ELEMENT;
	Q_INTERFACES(QQmlParserStatus);
	Q_DISABLE_COPY_MOVE(PolkitAgent);

	/// The D-Bus path that this agent listener will use.
	///
	/// If not set, a default of /org/quickshell/Polkit will be used.
	Q_PROPERTY(QString path READ path WRITE setPath);

	/// Indicates whether the agent registered successfully and is in use.
	Q_PROPERTY(bool isRegistered READ default NOTIFY isRegisteredChanged BINDABLE isRegistered);

	/// Indicates an ongoing authentication request.
	///
	/// If this is true, other properties such as @@message and @@iconName will
	/// also be populated with relevant information.
	Q_PROPERTY(bool isActive READ default NOTIFY isActiveChanged BINDABLE isActive);

	/// The current authentication state if an authentication request is active.
	///
	/// Null when no authentication request is active.
	Q_PROPERTY(qs::service::polkit::AuthFlow* flow READ default NOTIFY flowChanged BINDABLE flow);

	/// Requests that are waiting for the active @@flow to finish, oldest first.
	///
	/// A request leaves the queue when it becomes the active @@flow, is denied
	/// using @@QueuedAuthRequest.deny(), or is cancelled by the PolKit daemon.
	QSDOC_TYPE_OVERRIDE(ObjectModel<qs::service::polkit::QueuedAuthRequest>*);
	Q_PROPERTY(UntypedObjectModel* queue READ queue CONSTANT);

public:
	explicit PolkitAgent(QObject* parent = nullptr): QObject(parent) {};
	~PolkitAgent() override;

	void classBegin() override {};
	void componentComplete() override;

	[[nodiscard]] QString path() const { return this->mPath; };
	void setPath(const QString& path);

	[[nodiscard]] UntypedObjectModel* queue() const;

	[[nodiscard]] QBindable<AuthFlow*> flow() { return &this->bFlow; };
	[[nodiscard]] QBindable<bool> isActive() { return &this->bIsActive; };
	[[nodiscard]] QBindable<bool> isRegistered() { return &this->bIsRegistered; };

signals:
	/// Emitted when an application makes a request that requires authentication.
	///
	/// At this point, @@state will be populated with relevant information.
	/// Note that signals for conversation outcome are emitted from the @@AuthFlow instance.
	void authenticationRequestStarted();

	void isRegisteredChanged();
	void isActiveChanged();
	void flowChanged();

private:
	QString mPath = "";

	Q_OBJECT_BINDABLE_PROPERTY(PolkitAgent, AuthFlow*, bFlow, &PolkitAgent::flowChanged);
	Q_OBJECT_BINDABLE_PROPERTY(PolkitAgent, bool, bIsActive, &PolkitAgent::isActiveChanged);
	Q_OBJECT_BINDABLE_PROPERTY(PolkitAgent, bool, bIsRegistered, &PolkitAgent::isRegisteredChanged);
};
} // namespace qs::service::polkit
