#include "wrapper.h"

#include <KScreen/Config>
#include <KScreen/GetConfigOperation>
#include <KScreen/Output>
#include <KScreen/SetConfigOperation>
#include <QGuiApplication>
#include <QList>
#include <QString>

#include <cstdlib>
#include <cstring>
#include <exception>

namespace {

QGuiApplication &guiApplication()
{
	if (QGuiApplication::instance() != nullptr) {
		return *static_cast<QGuiApplication *>(QGuiApplication::instance());
	}

	static int argc = 1;
	static char applicationName[] = "kde-trayrotate";
	static char *argv[] = {applicationName, nullptr};
	static QGuiApplication application(argc, argv);
	return application;
}

void setError(char **error, const QString &message)
{
	if (error == nullptr) {
		return;
	}

	const QByteArray bytes = message.toUtf8();
	char *copy = static_cast<char *>(std::malloc(bytes.size() + 1));
	if (copy == nullptr) {
		return;
	}

	std::memcpy(copy, bytes.constData(), bytes.size() + 1);
	*error = copy;
}

void setError(char **error, const char *message)
{
	setError(error, QString::fromUtf8(message));
}

KScreen::ConfigPtr getConfig(char **error)
{
	KScreen::GetConfigOperation operation;
	if (!operation.exec()) {
		setError(error, operation.errorString());
		return {};
	}

	KScreen::ConfigPtr config = operation.config();
	if (!config) {
		setError(error, "libKF6Screen returned no screen configuration");
	}
	return config;
}

bool validPolicy(int policy)
{
	return policy >= static_cast<int>(KScreen::Output::AutoRotatePolicy::Never)
		&& policy <= static_cast<int>(KScreen::Output::AutoRotatePolicy::Always);
}

} // namespace

int kde_trayrotate_get_status(KDETrayRotateStatus *status)
{
	if (status == nullptr) {
		return 0;
	}

	status->outputs = nullptr;
	status->output_count = 0;
	status->error = nullptr;

	try {
		guiApplication();
		KScreen::ConfigPtr config = getConfig(&status->error);
		if (!config) {
			return 0;
		}

		const KScreen::OutputList outputMap = config->outputs();
		if (outputMap.isEmpty()) {
			setError(&status->error, "no outputs found");
			return 0;
		}

		const QList<KScreen::OutputPtr> outputs = outputMap.values();
		qsizetype output_count = 0;
		for (const KScreen::OutputPtr &output : outputs) {
			if (output->capabilities() & KScreen::Output::Capability::AutoRotation) {
				++output_count;
			}
		}

		if (output_count == 0) {
			return 1;
		}

		status->outputs = static_cast<KDETrayRotateAutoRotateState *>(
			std::calloc(output_count, sizeof(KDETrayRotateAutoRotateState)));
		if (status->outputs == nullptr) {
			setError(&status->error, "failed to allocate output status");
			return 0;
		}

		status->output_count = output_count;
		qsizetype status_index = 0;
		for (qsizetype i = 0; i < outputs.size(); ++i) {
			if (!(outputs.at(i)->capabilities()
				  & KScreen::Output::Capability::AutoRotation)) {
				continue;
			}

			status->outputs[status_index].output_index = i + 1;
			status->outputs[status_index].auto_rotate_policy =
				static_cast<int>(outputs.at(i)->autoRotatePolicy());
			++status_index;
		}
		return 1;
	} catch (const std::exception &exception) {
		std::free(status->outputs);
		status->outputs = nullptr;
		status->output_count = 0;
		setError(&status->error, exception.what());
	} catch (...) {
		std::free(status->outputs);
		status->outputs = nullptr;
		status->output_count = 0;
		setError(&status->error, "unknown exception from libKF6Screen");
	}

	return 0;
}

int kde_trayrotate_set_auto_rotate_policy(size_t output_index,
										  int policy,
										  char **error)
{
	if (error != nullptr) {
		*error = nullptr;
	}

	try {
		guiApplication();
		if (!validPolicy(policy)) {
			setError(error, "invalid auto-rotate policy");
			return 0;
		}

		KScreen::ConfigPtr config = getConfig(error);
		if (!config) {
			return 0;
		}

		const KScreen::OutputList outputMap = config->outputs();
		const QList<KScreen::OutputPtr> outputs = outputMap.values();
		if (output_index >= static_cast<size_t>(outputs.size())) {
			setError(error, "output index out of range");
			return 0;
		}

		outputs.at(static_cast<qsizetype>(output_index))
			->setAutoRotatePolicy(
				static_cast<KScreen::Output::AutoRotatePolicy>(policy));

		KScreen::SetConfigOperation operation(config);
		if (!operation.exec()) {
			setError(error, operation.errorString());
			return 0;
		}
		return 1;
	} catch (const std::exception &exception) {
		setError(error, exception.what());
	} catch (...) {
		setError(error, "unknown exception from libKF6Screen");
	}

	return 0;
}

void kde_trayrotate_free_status(KDETrayRotateStatus *status)
{
	if (status == nullptr) {
		return;
	}

	std::free(status->outputs);
	std::free(status->error);
	status->outputs = nullptr;
	status->output_count = 0;
	status->error = nullptr;
}

void kde_trayrotate_free_error(char *error)
{
	std::free(error);
}
