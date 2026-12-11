#include "cmetadata.h"

#include <QBuffer>
#include <QFile>
#include <QFileInfo>
#include <QImageWriter>

// version is set by VERSION in Image2Mosaic.pro
#ifndef APP_VERSION
#define APP_VERSION "1.0"
#endif

namespace
{
    // TIFF/EXIF field types
    const quint16   TYPE_ASCII = 2;
    const quint16   TYPE_SHORT = 3;
    const quint16   TYPE_LONG = 4;
    const quint16   TYPE_RATIONAL = 5;
    const quint16   TYPE_UNDEFINED = 7;

    // EXIF tags used
    const quint16   TAG_X_RESOLUTION = 0x011A;
    const quint16   TAG_Y_RESOLUTION = 0x011B;
    const quint16   TAG_RESOLUTION_UNIT = 0x0128;
    const quint16   TAG_SOFTWARE = 0x0131;
    const quint16   TAG_DATE_TIME = 0x0132;
    const quint16   TAG_YCBCR_POSITIONING = 0x0213;
    const quint16   TAG_EXIF_IFD_POINTER = 0x8769;
    const quint16   TAG_EXIF_VERSION = 0x9000;
    const quint16   TAG_COMPONENTS_CONFIGURATION = 0x9101;
    const quint16   TAG_USER_COMMENT = 0x9286;
    const quint16   TAG_FLASHPIX_VERSION = 0xA000;
    const quint16   TAG_COLOR_SPACE = 0xA001;
    const quint16   TAG_PIXEL_X_DIMENSION = 0xA002;
    const quint16   TAG_PIXEL_Y_DIMENSION = 0xA003;

    // maximum size of the data in a JPEG APP1 segment
    const int       MAX_APP1_DATA = 65533;

    struct IfdEntry
    {
        quint16     tag;
        quint16     type;
        quint32     count;
        QByteArray  data;
    };

    // all values are written little-endian ("II" byte order)
    void append16( QByteArray& bytes, quint16 value )
    {
        bytes.append( char(value & 0xFF) );
        bytes.append( char((value >> 8) & 0xFF) );
    }

    void append32( QByteArray& bytes, quint32 value )
    {
        append16( bytes, quint16(value & 0xFFFF) );
        append16( bytes, quint16(value >> 16) );
    }

    QByteArray short16( quint16 value )
    {
        QByteArray bytes;
        append16( bytes, value );
        return bytes;
    }

    QByteArray long32( quint32 value )
    {
        QByteArray bytes;
        append32( bytes, value );
        return bytes;
    }

    QByteArray rational( quint32 numerator, quint32 denominator )
    {
        QByteArray bytes;
        append32( bytes, numerator );
        append32( bytes, denominator );
        return bytes;
    }

    // EXIF ASCII fields are 7-bit and null terminated
    QByteArray asciiField( const QString& text )
    {
        QByteArray bytes;
        for( const QChar ch : text )
        {
            bytes.append( ch.unicode() < 128 ? char(ch.unicode()) : '?' );
        }
        bytes.append( '\0' );
        return bytes;
    }

    // CRC-32 as used by PNG chunks (polynomial 0xEDB88320)
    quint32 crc32( const QByteArray& bytes )
    {
        quint32 crc = 0xFFFFFFFF;
        for( const char byte : bytes )
        {
            crc ^= quint8(byte);
            for( int bit = 0; bit < 8; bit++ )
            {
                crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320 : (crc >> 1);
            }
        }
        return crc ^ 0xFFFFFFFF;
    }

    void appendBigEndian32( QByteArray& bytes, quint32 value )
    {
        bytes.append( char((value >> 24) & 0xFF) );
        bytes.append( char((value >> 16) & 0xFF) );
        bytes.append( char((value >> 8) & 0xFF) );
        bytes.append( char(value & 0xFF) );
    }

    // writes one IFD (entries + their data) to be located at ifdOffset in the TIFF block
    // entries must be in ascending tag order
    QByteArray writeIfd( const QList<IfdEntry>& entries, quint32 ifdOffset )
    {
        QByteArray  ifd;
        QByteArray  data;
        quint32     dataOffset = ifdOffset + 2 + 12*entries.size() + 4;

        append16( ifd, quint16(entries.size()) );
        for( const IfdEntry& entry : entries )
        {
            append16( ifd, entry.tag );
            append16( ifd, entry.type );
            append32( ifd, entry.count );
            if( entry.data.size() <= 4 )
            {
                // small values are stored in the entry itself, padded to 4 bytes
                QByteArray value = entry.data;
                value.append( QByteArray(4 - value.size(), '\0') );
                ifd.append( value );
            }
            else
            {
                append32( ifd, dataOffset + data.size() );
                data.append( entry.data );
                if( data.size() % 2 )
                {
                    data.append( '\0' );    // keep offsets word aligned
                }
            }
        }
        append32( ifd, 0 );     // no further IFD
        return ifd + data;
    }
}


CMetadata::CMetadata()
{
    mDateTime = QDateTime::currentDateTime();
}


void
CMetadata::add( const QString& name, const QString& value )
{
    mEntries.append( qMakePair(name, value) );
}


QString
CMetadata::getText() const
{
    QString text = APP_NAME + " " + APP_VERSION;
    for( const auto& entry : mEntries )
    {
        text += "; " + entry.first + ": " + entry.second;
    }
    return text;
}


bool
CMetadata::saveImage( const QImage& image, const QString& fileName, QString* pError ) const
{
    QString suffix = QFileInfo(fileName).suffix().toLower();
    if( suffix == "png" )
    {
        return savePng( image, fileName, pError );
    }
    return saveJpeg( image, fileName, pError );
}


bool
CMetadata::savePng( const QImage& image, const QString& fileName, QString* pError ) const
{
    QImage taggedImage = image;
    taggedImage.setText( "Software", QString(APP_NAME) + " " + APP_VERSION );
    taggedImage.setText( "Creation Time", mDateTime.toString(Qt::RFC2822Date) );
    taggedImage.setText( "Comment", getText() );

    // encode the PNG (with its text chunks) in memory first
    QByteArray png;
    QBuffer buffer( &png );
    buffer.open( QIODevice::WriteOnly );
    QImageWriter writer( &buffer, "png" );
    if( !writer.write(taggedImage) )
    {
        if( pError ) *pError = writer.errorString();
        return false;
    }
    buffer.close();

    // PNG signature (8 bytes) is followed by the IHDR chunk (25 bytes)
    const int ihdrEnd = 8 + 25;
    if( png.size() < ihdrEnd || png.mid(12, 4) != "IHDR" )
    {
        if( pError ) *pError = "PNG encoder produced unexpected data";
        return false;
    }

    // insert an eXIf chunk (same EXIF data as JPEG) straight after IHDR,
    // as the PNG specification requires it to come before the image data
    QByteArray typeAndData = QByteArray("eXIf") + buildExifTiff( image.size() );
    QByteArray chunk;
    appendBigEndian32( chunk, quint32(typeAndData.size() - 4) );
    chunk.append( typeAndData );
    appendBigEndian32( chunk, crc32(typeAndData) );
    png.insert( ihdrEnd, chunk );

    QFile file( fileName );
    if( !file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(png) != png.size() )
    {
        if( pError ) *pError = file.errorString();
        return false;
    }
    file.close();
    return true;
}


bool
CMetadata::saveJpeg( const QImage& image, const QString& fileName, QString* pError ) const
{
    // encode the JPEG in memory first
    QByteArray jpeg;
    QBuffer buffer( &jpeg );
    buffer.open( QIODevice::WriteOnly );
    QImageWriter writer( &buffer, "jpeg" );
    writer.setQuality( 100 );
    if( !writer.write(image) )
    {
        if( pError ) *pError = writer.errorString();
        return false;
    }
    buffer.close();

    if( jpeg.size() < 4 || uchar(jpeg[0]) != 0xFF || uchar(jpeg[1]) != 0xD8 )
    {
        if( pError ) *pError = "JPEG encoder produced unexpected data";
        return false;
    }

    // insert EXIF block after the start-of-image marker and any JFIF (APP0) segment
    int insertPos = 2;
    if( uchar(jpeg[2]) == 0xFF && uchar(jpeg[3]) == 0xE0 && jpeg.size() > 6 )
    {
        int app0Length = (uchar(jpeg[4]) << 8) | uchar(jpeg[5]);
        insertPos = 4 + app0Length;
    }
    QByteArray exif = buildExifSegment( image.size() );
    if( !exif.isEmpty() )
    {
        jpeg.insert( insertPos, exif );
    }

    QFile file( fileName );
    if( !file.open(QIODevice::WriteOnly | QIODevice::Truncate) || file.write(jpeg) != jpeg.size() )
    {
        if( pError ) *pError = file.errorString();
        return false;
    }
    file.close();
    return true;
}


QByteArray
CMetadata::buildExifTiff( QSize imageSize ) const
{
    QString text = getText();

    // Exif sub-IFD: version and user comment
    // the comment is plain ASCII: readers disagree on the byte order of UNICODE comments
    // (macOS Preview shows little-endian UNICODE text as Chinese characters)
    QByteArray userComment = QByteArray("ASCII\0\0\0", 8) + asciiField(text).chopped(1);
    QList<IfdEntry> exifEntries = {
        { TAG_EXIF_VERSION, TYPE_UNDEFINED, 4, QByteArray("0232") },
        { TAG_COMPONENTS_CONFIGURATION, TYPE_UNDEFINED, 4, QByteArray("\x01\x02\x03\x00", 4) },   // Y Cb Cr
        { TAG_USER_COMMENT, TYPE_UNDEFINED, quint32(userComment.size()), userComment },
        { TAG_FLASHPIX_VERSION, TYPE_UNDEFINED, 4, QByteArray("0100") },
        { TAG_COLOR_SPACE, TYPE_SHORT, 1, short16(1) },                                         // sRGB
        { TAG_PIXEL_X_DIMENSION, TYPE_LONG, 1, long32(quint32(imageSize.width())) },
        { TAG_PIXEL_Y_DIMENSION, TYPE_LONG, 1, long32(quint32(imageSize.height())) }
    };

    // main IFD (IFD0)
    QByteArray software = asciiField( QString(APP_NAME) + " " + APP_VERSION );
    QByteArray dateTime = asciiField( mDateTime.toString("yyyy:MM:dd HH:mm:ss") );
    QList<IfdEntry> ifd0Entries = {
        { TAG_X_RESOLUTION, TYPE_RATIONAL, 1, rational(72, 1) },
        { TAG_Y_RESOLUTION, TYPE_RATIONAL, 1, rational(72, 1) },
        { TAG_RESOLUTION_UNIT, TYPE_SHORT, 1, short16(2) },                                     // inches
        { TAG_SOFTWARE, TYPE_ASCII, quint32(software.size()), software },
        { TAG_DATE_TIME, TYPE_ASCII, quint32(dateTime.size()), dateTime },
        { TAG_YCBCR_POSITIONING, TYPE_SHORT, 1, short16(1) },                                   // centred
        { TAG_EXIF_IFD_POINTER, TYPE_LONG, 1, long32(0) }
    };
    const int exifPointerIndex = 6;

    // TIFF header: little-endian byte order, magic number 42, IFD0 at offset 8
    QByteArray tiff;
    tiff.append( "II" );
    append16( tiff, 42 );
    append32( tiff, 8 );

    // IFD0 size does not depend on the pointer value, so lay it out once to find
    // where the Exif sub-IFD will start, then write it with the real pointer
    quint32 exifIfdOffset = 8 + writeIfd( ifd0Entries, 8 ).size();
    ifd0Entries[exifPointerIndex].data = long32( exifIfdOffset );
    tiff.append( writeIfd(ifd0Entries, 8) );
    tiff.append( writeIfd(exifEntries, exifIfdOffset) );

    return tiff;
}


QByteArray
CMetadata::buildExifSegment( QSize imageSize ) const
{
    QByteArray segmentData = QByteArray("Exif\0\0", 6) + buildExifTiff( imageSize );
    if( segmentData.size() > MAX_APP1_DATA )
    {
        return QByteArray();    // too large for one segment; save image without EXIF
    }

    // APP1 marker and big-endian length (includes the 2 length bytes)
    QByteArray segment;
    segment.append( char(0xFF) );
    segment.append( char(0xE1) );
    int length = segmentData.size() + 2;
    segment.append( char((length >> 8) & 0xFF) );
    segment.append( char(length & 0xFF) );
    segment.append( segmentData );
    return segment;
}
