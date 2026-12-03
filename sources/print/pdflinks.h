/*
	Copyright 2006-2026 The QElectroTech Team
	This file is part of QElectroTech.

	QElectroTech is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 2 of the License, or
	(at your option) any later version.
*/
#ifndef PDFLINKS_H
#define PDFLINKS_H

#include <QRectF>
#include <QString>
#include <QVector>

/**
	A clickable area of a PDF page: rect in PDF points (origin at the
	bottom left of the page), and the index (from 0) of the page to open.
*/
struct PdfLink
{
	QRectF rect;
	int target_page = -1;
};

namespace PdfLinks
{
	bool addLinks(const QString &file_path,
				  const QVector<QVector<PdfLink>> &links_by_page);
}

#endif // PDFLINKS_H
