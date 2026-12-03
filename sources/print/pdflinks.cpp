/*
	Copyright 2006-2026 The QElectroTech Team
	This file is part of QElectroTech.

	QElectroTech is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 2 of the License, or
	(at your option) any later version.
*/
#include "pdflinks.h"

#include <QFile>
#include <QMap>
#include <QRegularExpression>

/*
	Add "go to page" link annotations to a PDF written by Qt, with an
	incremental update appended at the end of the file (the original
	content is kept as is).
*/
namespace {

	/// Position of the object @num in @data ("num 0 obj"), or -1
int findObject(const QByteArray &data, int num)
{
	const QByteArray key = QByteArray::number(num) + " 0 obj";
	int from = data.size();
	while (from > 0)
	{
		const int pos = data.lastIndexOf(key, from - 1);
		if (pos < 0) {
			return -1;
		}
		if (pos == 0 || data.at(pos-1) == '\n' || data.at(pos-1) == '\r' || data.at(pos-1) == ' ') {
			return pos;
		}
		from = pos;
	}
	return -1;
}

	/// Text between "obj" and "endobj" of object @num
QByteArray objectBody(const QByteArray &data, int num)
{
	const int pos = findObject(data, num);
	if (pos < 0) {
		return QByteArray();
	}
	const int start = data.indexOf("obj", pos) + 3;
	const int end = data.indexOf("endobj", start);
	if (end < 0) {
		return QByteArray();
	}
	return data.mid(start, end - start).trimmed();
}

	/// Number of the object referenced by /key in @dict ("/key N 0 R")
int refValue(const QByteArray &dict, const QByteArray &key)
{
	QRegularExpression re(QString::fromLatin1(key) + QStringLiteral("\\s+(\\d+)\\s+0\\s+R"));
	auto match = re.match(QString::fromLatin1(dict));
	return match.hasMatch() ? match.captured(1).toInt() : -1;
}

QByteArray num(qreal value) {
	return QByteArray::number(value, 'f', 2);
}
}

bool PdfLinks::addLinks(const QString &file_path,
						const QVector<QVector<PdfLink>> &links_by_page)
{
	bool has_link = false;
	for (const auto &page : links_by_page) {
		if (!page.isEmpty()) {
			has_link = true;
		}
	}
	if (!has_link) {
		return true;
	}

	QFile file(file_path);
	if (!file.open(QIODevice::ReadOnly)) {
		return false;
	}
	const QByteArray data = file.readAll();
	file.close();

		//Trailer of the file
	const int startxref_pos = data.lastIndexOf("startxref");
	const int trailer_pos = data.lastIndexOf("trailer");
	if (startxref_pos < 0 || trailer_pos < 0) {
		return false;
	}
	const QByteArray prev_xref = data.mid(startxref_pos + 9, 32).trimmed().split('\n').first().trimmed();
	const QByteArray trailer = data.mid(trailer_pos, startxref_pos - trailer_pos);
	QRegularExpression size_re(QStringLiteral("/Size\\s+(\\d+)"));
	auto size_match = size_re.match(QString::fromLatin1(trailer));
	const int root = refValue(trailer, "/Root");
	const int info = refValue(trailer, "/Info");
	if (!size_match.hasMatch() || root < 0) {
		return false;
	}
	int next_object = size_match.captured(1).toInt();

		//Pages, in order
	const int pages_obj = refValue(objectBody(data, root), "/Pages");
	const QByteArray pages_dict = objectBody(data, pages_obj);
	const int kids_pos = pages_dict.indexOf("/Kids");
	if (kids_pos < 0) {
		return false;
	}
	const int kids_start = pages_dict.indexOf('[', kids_pos);
	const int kids_end = pages_dict.indexOf(']', kids_start);
	QVector<int> pages;
	QRegularExpression ref_re(QStringLiteral("(\\d+)\\s+0\\s+R"));
	auto it = ref_re.globalMatch(QString::fromLatin1(pages_dict.mid(kids_start, kids_end - kids_start)));
	while (it.hasNext()) {
		pages << it.next().captured(1).toInt();
	}
	if (pages.isEmpty()) {
		return false;
	}

		//The update: link annotations, then the pages that show them
	QByteArray update;
	if (!data.endsWith('\n')) {
		update = "\n";
	}
	const qint64 base = data.size();
	QMap<int, qint64> offsets;

	for (int p = 0 ; p < pages.size() && p < links_by_page.size() ; ++p)
	{
		const auto &links = links_by_page.at(p);
		QList<int> annots;
		for (const auto &link : links)
		{
			if (link.target_page < 0 || link.target_page >= pages.size()) {
				continue;
			}
			const int obj = next_object++;
			offsets.insert(obj, base + update.size());
			update += QByteArray::number(obj) + " 0 obj\n<< /Type /Annot /Subtype /Link /Rect ["
					+ num(link.rect.left()) + " " + num(link.rect.top()) + " "
					+ num(link.rect.right()) + " " + num(link.rect.bottom())
					+ "] /Border [0 0 0] /Dest [" + QByteArray::number(pages.at(link.target_page))
					+ " 0 R /Fit] >>\nendobj\n";
			annots << obj;
		}
		if (annots.isEmpty()) {
			continue;
		}

		QByteArray refs;
		for (int a : annots) {
			refs += " " + QByteArray::number(a) + " 0 R";
		}

		QByteArray page = objectBody(data, pages.at(p));
		const int annots_pos = page.indexOf("/Annots");
		if (annots_pos >= 0)
		{
			const int bracket = page.indexOf('[', annots_pos);
			const int arr_ref = refValue(page, "/Annots");
			const int ref_end = page.indexOf(" R", annots_pos);
			if (arr_ref >= 0 && (bracket < 0 || (ref_end >= 0 && ref_end < bracket)))
			{
					//Annotations in a separate array object: write it again
				QByteArray arr = objectBody(data, arr_ref);
				const int close = arr.lastIndexOf(']');
				if (close < 0) {
					continue;
				}
				arr.insert(close, refs + " ");
				offsets.insert(arr_ref, base + update.size());
				update += QByteArray::number(arr_ref) + " 0 obj\n" + arr + "\nendobj\n";
				continue;
			}
			const int close = page.indexOf(']', bracket);
			page.insert(close, refs + " ");
		}
		else
		{
			const int close = page.lastIndexOf(">>");
			if (close < 0) {
				continue;
			}
			page.insert(close, "/Annots [" + refs + " ]\n");
		}
		offsets.insert(pages.at(p), base + update.size());
		update += QByteArray::number(pages.at(p)) + " 0 obj\n" + page + "\nendobj\n";
	}

	if (offsets.isEmpty()) {
		return true;
	}

		//Cross-reference section of the update
	const qint64 xref_pos = base + update.size();
	update += "xref\n";
	for (auto i = offsets.constBegin() ; i != offsets.constEnd() ; ++i) {
		update += QByteArray::number(i.key()) + " 1\n"
				+ QByteArray::number(i.value()).rightJustified(10, '0') + " 00000 n \n";
	}
	update += "trailer\n<< /Size " + QByteArray::number(next_object)
			+ " /Root " + QByteArray::number(root) + " 0 R";
	if (info >= 0) {
		update += " /Info " + QByteArray::number(info) + " 0 R";
	}
	update += " /Prev " + prev_xref + " >>\nstartxref\n"
			+ QByteArray::number(xref_pos) + "\n%%EOF\n";

	if (!file.open(QIODevice::Append)) {
		return false;
	}
	const bool ok = file.write(update) == update.size();
	file.close();
	return ok;
}
