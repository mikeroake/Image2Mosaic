#ifndef CMETADATA_H
#define CMETADATA_H

#include <QImage>
#include <QList>
#include <QPair>
#include <QString>
#include <QDateTime>

// CMetadata records the settings used to render a mosaic and saves them
// inside the mosaic image file, replacing the Exiv2 library.
//
//  JPEG: written as an EXIF block (APP1 segment); the settings go in UserComment,
//        alongside Software and DateTime
//  PNG:  written as an eXIf chunk (the same EXIF data as JPEG) plus PNG text
//        chunks (Software, Creation Time, Comment) for older readers
//
// ImageDescription is left free for the user's own caption.
//
// Settings are "name: value" pairs separated by "; ", so the text is readable in
// Preview, exiftool and photo sites, and can later be
// read back by the app to recreate a mosaic.

class CMetadata
{
public:
    CMetadata();

    void        add( const QString& name, const QString& value );
    QString     getText() const;

    // saves image as JPEG or PNG (chosen from the file extension) with metadata
    bool        saveImage( const QImage& image, const QString& fileName, QString* pError ) const;

private:
    bool        saveJpeg( const QImage& image, const QString& fileName, QString* pError ) const;
    bool        savePng( const QImage& image, const QString& fileName, QString* pError ) const;
    QByteArray  buildExifTiff( QSize imageSize ) const;
    QByteArray  buildExifSegment( QSize imageSize ) const;

    QList<QPair<QString,QString>>   mEntries;
    QDateTime                       mDateTime;
};

const QString APP_NAME = "Image2Mosaic";

#endif // CMETADATA_H
