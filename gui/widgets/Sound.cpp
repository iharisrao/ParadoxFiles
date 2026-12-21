#include "widgets/Sound.h"

#include <QAbstractButton>
#include <QApplication>
#include <QByteArray>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QMouseEvent>
#include <QString>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#endif
#endif

namespace
{
    const int EFFECT_COUNT = 5;
    const char* const EFFECT_FILES[EFFECT_COUNT] = {"click", "type_tick", "whoosh", "pin", "sting"};
    QByteArray effectData[EFFECT_COUNT];
    bool isMuted = false;
    bool musicReady = false;

    const QByteArray& loadEffect(Sound::Effect effect)
    {
        int index = static_cast<int>(effect);
        if (effectData[index].isEmpty()) {
            QFile file(QString(":/assets/sounds/%1.wav").arg(EFFECT_FILES[index]));
            if (file.open(QIODevice::ReadOnly)) {
                effectData[index] = file.readAll();
            }
        }
        return effectData[index];
    }

    void sendCommand(const QString& command)
    {
#ifdef _WIN32
        mciSendStringW(reinterpret_cast<LPCWSTR>(command.utf16()), nullptr, 0, nullptr);
#else
        Q_UNUSED(command);
#endif
    }

    class ClickListener : public QObject
    {
    public:
        explicit ClickListener(QObject* parent)
            : QObject(parent)
        {
        }

    protected:
        bool eventFilter(QObject* watched, QEvent* event) override
        {
            if (event->type() == QEvent::MouseButtonPress) {
                QAbstractButton* button = dynamic_cast<QAbstractButton*>(watched);
                QMouseEvent* mouse = static_cast<QMouseEvent*>(event);
                if (button != nullptr && button->isEnabled() && mouse->button() == Qt::LeftButton) {
                    Sound::play(Sound::Effect::Click);
                }
            }
            return QObject::eventFilter(watched, event);
        }
    };
}

void Sound::startMusic()
{
    if (musicReady) {
        return;
    }
    QFile source(":/assets/sounds/music_noir.wav");
    if (!source.exists()) {
        return;
    }
    QString path = QDir::temp().filePath("paradox_files_music.wav");
    QFile existing(path);
    if (existing.exists() && existing.size() != source.size()) {
        existing.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
        existing.remove();
    }
    if (!QFile::exists(path) && !source.copy(path)) {
        return;
    }
    musicReady = true;
    sendCommand("open \"" + QDir::toNativeSeparators(path) + "\" type mpegvideo alias paradoxmusic");
    sendCommand("setaudio paradoxmusic volume to 320");
    if (!isMuted) {
        sendCommand("play paradoxmusic repeat");
    }
    QObject::connect(qApp, &QCoreApplication::aboutToQuit, qApp, []() { Sound::shutdown(); });
}

void Sound::installClickSounds()
{
    qApp->installEventFilter(new ClickListener(qApp));
}

void Sound::toggleMute()
{
    isMuted = !isMuted;
    if (musicReady) {
        sendCommand(isMuted ? "pause paradoxmusic" : "play paradoxmusic repeat");
    }
#ifdef _WIN32
    if (isMuted) {
        PlaySoundW(nullptr, nullptr, 0);
    }
#endif
}

bool Sound::muted()
{
    return isMuted;
}

void Sound::play(Effect effect)
{
    if (isMuted) {
        return;
    }
    const QByteArray& bytes = loadEffect(effect);
    if (bytes.isEmpty()) {
        return;
    }
#ifdef _WIN32
    PlaySoundW(reinterpret_cast<LPCWSTR>(bytes.constData()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
#endif
}

void Sound::shutdown()
{
#ifdef _WIN32
    PlaySoundW(nullptr, nullptr, 0);
#endif
    if (musicReady) {
        sendCommand("close paradoxmusic");
        musicReady = false;
    }
}
