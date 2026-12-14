/*
	Copyright 2006-2026 The QElectroTech Team
	This file is part of QElectroTech.
	
	QElectroTech is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 2 of the License, or
	(at your option) any later version.
	
	QElectroTech is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.
	
	You should have received a copy of the GNU General Public License
	along with QElectroTech.  If not, see <http://www.gnu.org/licenses/>.
*/
#include "terminalstripdrawer.h"

#include <QFontMetricsF>
#include <QHash>
#include <QPainter>
#include <QRegularExpression>

#include <algorithm>

namespace TerminalStripDrawer {

/**
 * @brief TerminalStripDrawer::TerminalStripDrawer
 * @param strip
 * @param pattern
 */
TerminalStripDrawer::TerminalStripDrawer(QSharedPointer<AbstractTerminalStripInterface> strip,
										 QSharedPointer<TerminalStripLayoutPattern> layout) :
	m_strip { strip },
	m_pattern { layout }
{}

void TerminalStripDrawer::setStrip(QSharedPointer<AbstractTerminalStripInterface> strip)
{
	m_strip = strip;
}

/**
 * @brief TerminalStripDrawer::paint
 * @param painter
 */
void TerminalStripDrawer::paint(QPainter *painter)
{
    if (m_strip && m_pattern)
    {
		m_united_xref_text_rect = QRectF();
            //To draw text, QPainter need a Qrect. Instead of create an instance
            //for each text, we re-use the same instance of QRect.
        QRect text_rect;
        painter->save();

		auto pen_{painter->pen()};
		pen_.setColor(Qt::black);
		pen_.setWidth(1);

		auto brush_ = painter->brush();
		brush_.setColor(Qt::white);

        painter->setFont(m_pattern->font());

        painter->setPen(pen_);
        painter->setBrush(brush_);

        if (m_preview_draw)
        {
            painter->save();
            painter->setPen(Qt::blue);
            painter->drawRect(boundingRect());
            painter->drawLine(QPointF{boundingRect().left(), boundingRect().center().y()},
                              QPointF{boundingRect().right(), boundingRect().center().y()});
            painter->restore();
        }

			//Draw header
		painter->drawRect(m_pattern->m_header_rect);

			//Draw the header text
		painter->save();

		if (m_pattern->m_header_text_orientation == Qt::Horizontal)
		{
			text_rect.setRect(0,m_pattern->m_header_rect.y(),m_pattern->m_header_rect.width(),m_pattern->m_header_rect.height());
		}
		else
		{
			painter->translate(m_pattern->m_header_rect.bottomLeft());
			painter->rotate(270);
			text_rect.setRect(0,0,m_pattern->m_header_rect.height(),m_pattern->m_header_rect.width());
		}

			//Only the name of the strip: installation and location are
			//already in the title block of the folio
        const auto text_{m_strip->name()};
        painter->drawText(text_rect, text_, m_pattern->headerTextOption());
		painter->restore();

            //Move painter pos to next drawing
        painter->translate(m_pattern->m_header_rect.width(),0);
        qreal x_offset{m_pattern->m_header_rect.width()};

			//Draw spacer
		painter->drawRect(m_pattern->m_spacer_rect);
			//Move painter pos to next drawing
		painter->translate(m_pattern->m_spacer_rect.width(),0);
		x_offset += m_pattern->m_spacer_rect.width();

            //Draw terminals
        const auto terminals_text_orientation{m_pattern->m_terminals_text_orientation};
        const auto terminals_text_option{m_pattern->terminalsTextOption()};
        const auto terminals_text_height{m_pattern->m_terminals_text_height};
        const auto terminals_text_y{m_pattern->m_terminals_text_y};
        QRectF terminal_rect;

		const auto xref_text_orientation{m_pattern->m_xref_text_orientation};
		const auto xref_text_option{m_pattern->xrefTextOption()};
		const auto xref_text_height{m_pattern->m_xref_text_height};
		const auto xref_text_y{m_pattern->m_xref_text_y};
		QRectF xref_rect;

			//Under the strip, along the wire of each terminal: the wire
			//number, the arrival and the core of the cable. A zone is
			//reserved only if one terminal of the strip at least use it.
		const auto strip_height{stripHeight()};
		const auto zones_{belowZones()};
		const qreal wire_line_length{6};
		const auto zones_top{strip_height + wire_line_length};
		const auto zones_bottom{zones_top + zones_.wire + zones_.arrival + zones_.core};
		QTextOption below_text_option{Qt::AlignRight | Qt::AlignBottom};
		below_text_option.setWrapMode(QTextOption::NoWrap);


		QHash<QUuid, QVector<QPointF>> bridges_anchor_points;

		m_hovered_xref = hoverTerminal{};
		int physical_index = 0;
            //Loop over physical terminals
        for (const auto &physical_t : m_strip->physicalTerminal())
        {
                //Get the good offset according to how many level have the current physical terminal
            const QVector<QSharedPointer<AbstractRealTerminalInterface>> real_terminal_vector{physical_t->realTerminals()};
            const auto real_t_count{real_terminal_vector.size()};
            const auto offset_{4 - real_t_count};

				//Loop over real terminals
			for (auto i=0 ; i<real_t_count ; ++i)
			{
				const auto index_ = offset_ + i;
				if (index_ >= 4) {
					break;
				}

                terminal_rect = m_pattern->m_terminal_rect[index_];
                    //Draw terminal rect
                painter->drawRect(terminal_rect);
                    //Draw a stronger line if the current terminal have level
                    //and the current level is the first
                if (real_t_count > 1 && i == 0)
                {
                    painter->save();
                    pen_ = painter->pen();
                    pen_.setWidth(4);
                    pen_.setCapStyle(Qt::FlatCap);
                    painter->setPen(pen_);
                    const auto p1 { terminal_rect.topLeft() };
                        //We can't use terminal_rect.bottomLeft for p2 because
                        //the returned value deviate from the true value
                        //(see Qt documentation about QRect)
                    const QPointF p2 { p1.x(), p1.y() + terminal_rect.height() };
                    painter->drawLine(p1, p2);
                    painter->restore();
                }

				if(m_preview_draw)
                {
                    painter->save();
                    painter->setPen(Qt::yellow);
                    painter->drawLine(QPointF{terminal_rect.x(), terminal_rect.y() + terminal_rect.height()/2},
                                      QPointF{terminal_rect.width(), terminal_rect.y() + terminal_rect.height()/2});
                    painter->restore();
				}

                    //Draw text
                painter->save();
                text_rect.setRect(0, terminals_text_y, terminal_rect.width(), terminals_text_height);
                if (terminals_text_orientation == Qt::Vertical)
                {
                    painter->translate(text_rect.bottomLeft());
                    painter->rotate(270);
                    text_rect.setRect(0, 0, text_rect.height(), text_rect.width());
                }

                const auto shared_real_terminal{real_terminal_vector[i]};
				painter->drawText(text_rect,
								  shared_real_terminal ? shared_real_terminal->label() : QLatin1String(),
								  terminals_text_option);

				if (m_preview_draw)
				{
					painter->setPen(Qt::blue);
					painter->drawRect(text_rect);
				}

				painter->restore();

					//Draw the symbol of the type of terminal
				if (shared_real_terminal) {
					drawSymbol(painter, shared_real_terminal->symbol(),
							   QRectF{0, m_pattern->m_type_symbol_y,
									  terminal_rect.width(), m_pattern->m_type_symbol_height});
				}

					//Draw xref
				xref_rect.setRect(0, xref_text_y, terminal_rect.width(), xref_text_height);
				painter->save();
				if (xref_text_orientation == Qt::Vertical)
				{
					painter->translate(xref_rect.bottomLeft());
					painter->rotate(270);
					xref_rect.setRect(0, 0, xref_rect.height(), xref_rect.width());
				}

				QTransform transform;
				transform.translate(x_offset, 0);

				if (xref_text_orientation == Qt::Vertical)
				{
					transform.translate(0, xref_text_y + xref_text_height);
					transform.rotate(270);
				}

				auto xref_string = shared_real_terminal->xref();

				const auto mapped_xref_text_rect = transform.mapRect(painter->boundingRect(xref_rect, xref_string, xref_text_option));
				if (m_united_xref_text_rect.isNull()) {
					m_united_xref_text_rect = mapped_xref_text_rect;
				} else {
					m_united_xref_text_rect = m_united_xref_text_rect.united(mapped_xref_text_rect);
				}

					//if mouse hover the xref text, draw it in blue to advise user the xref is clickable.
				if (!m_mouse_hover_pos.isNull() && mapped_xref_text_rect.contains(m_mouse_hover_pos)) {
					painter->setPen(Qt::blue);
					m_hovered_xref.physical = physical_index;
					m_hovered_xref.real = i;
				}

				painter->drawText(xref_rect, xref_string, xref_text_option);

				if (m_preview_draw)
				{
					painter->setPen(Qt::blue);
					painter->drawRect(xref_rect);
				}
				painter->restore();

				const auto cable_name{shared_real_terminal->cable()};

					//Draw the wire under the terminal and its texts
				const auto wire_string{shared_real_terminal->conductor()};
				const auto arrival_string{shared_real_terminal->arrival()};
				const auto core_string{shared_real_terminal->cableWire()};
				if (!wire_string.isEmpty() || !arrival_string.isEmpty() ||
					!core_string.isEmpty() || !cable_name.isEmpty())
				{
					painter->save();
					const auto line_x{terminal_rect.width()/2};
					painter->drawLine(QPointF{line_x, terminal_rect.y() + terminal_rect.height()},
									  QPointF{line_x, zones_bottom});

					qreal y_{zones_top};
					const auto draw_zone = [&](const QString &text, qreal zone_height)
					{
						if (zone_height <= 0) {
							return;
						}
						if (!text.isEmpty())
						{
							painter->save();
							QRectF rect_{0, y_, line_x - 1, zone_height};
							painter->translate(rect_.bottomLeft());
							painter->rotate(270);
							rect_.setRect(0, 0, rect_.height(), rect_.width());
							painter->drawText(rect_, text, below_text_option);
							if (m_preview_draw) {
								painter->setPen(Qt::blue);
								painter->drawRect(rect_);
							}
							painter->restore();
						}
						y_ += zone_height;
					};
					draw_zone(wire_string, zones_.wire);
					draw_zone(arrival_string, zones_.arrival);
					draw_zone(core_string, zones_.core);
					painter->restore();
				}

					//Above the terminal: the wire of the top side
				const auto top_wire_string{shared_real_terminal->conductorTop()};
				const auto top_arrival_string{shared_real_terminal->arrivalTop()};
				if (!top_wire_string.isEmpty() || !top_arrival_string.isEmpty())
				{
					painter->save();
					const auto line_x{terminal_rect.width()/2};
					const auto top_end{-zones_.top()};
					painter->drawLine(QPointF{line_x, terminal_rect.y()},
									  QPointF{line_x, top_end});

						//From the terminal to the top: wire number, then arrival
					QTextOption top_text_option{Qt::AlignLeft | Qt::AlignBottom};
					top_text_option.setWrapMode(QTextOption::NoWrap);
					qreal y_{-6};
					const auto draw_top_zone = [&](const QString &text, qreal zone_height)
					{
						if (zone_height <= 0) {
							return;
						}
						if (!text.isEmpty())
						{
							painter->save();
							QRectF rect_{0, y_ - zone_height, line_x - 1, zone_height};
							painter->translate(rect_.bottomLeft());
							painter->rotate(270);
							rect_.setRect(0, 0, rect_.height(), rect_.width());
							painter->drawText(rect_, text, top_text_option);
							painter->restore();
						}
						y_ -= zone_height;
					};
					draw_top_zone(top_wire_string, zones_.top_wire);
					draw_top_zone(top_arrival_string, zones_.top_arrival);
					painter->restore();
				}

                    //Add bridge anchor
                if (shared_real_terminal->isBridged())
                {
                    painter->save();
                    if (QScopedPointer<AbstractBridgeInterface> bridge_ {
                        shared_real_terminal->bridge() })
                    {
                        const auto x_anchor{terminal_rect.width()/2};
                        const auto y_anchor {m_pattern->m_bridge_point_y_offset[index_]};
                        const auto radius_anchor{m_pattern->m_bridge_point_d/2};

						painter->setBrush(Qt::SolidPattern);
						painter->drawEllipse(QPointF(x_anchor, y_anchor),
											 radius_anchor, radius_anchor);

						auto anchor_points{bridges_anchor_points.value(bridge_->uuid())};
						anchor_points.append(QPointF(x_offset + x_anchor, y_anchor));
						bridges_anchor_points.insert(bridge_->uuid(), anchor_points);
					}
					painter->restore();
				}

                    //Move painter pos to next drawing
                painter->translate(terminal_rect.width(),0);
                x_offset += terminal_rect.width();
            }
			physical_index++;
        }
        painter->restore();

			//Draw the cables: a bar joining the wires, the tag with the
			//name of the cable and its destination at the end
		painter->save();
		painter->setFont(m_pattern->font());
			//The pen of the painter was restored to the one of the view,
			//which follow the theme of the interface: force black
		{
			QPen black_pen{Qt::black};
			black_pen.setWidth(1);
			painter->setPen(black_pen);
		}
		const auto layout_{cableLayout()};
		for (const auto &cable : qAsConst(layout_.cables))
		{
			painter->save();
			const auto lane_y{zones_bottom + 6 + cable.lane * layout_.lane_gap};
				//The wires go down to the bar of their cable
			for (const auto x : cable.wires_x) {
				painter->drawLine(QPointF{x, zones_bottom}, QPointF{x, lane_y});
			}
			auto pen_{painter->pen()};
			pen_.setWidth(2);
			painter->setPen(pen_);
			painter->drawLine(QPointF{cable.x1, lane_y}, QPointF{cable.x2, lane_y});
			pen_.setWidth(1);
			painter->setPen(pen_);

			const QRectF block{cable.block.translated(0, zones_bottom)};
			painter->drawLine(QPointF{cable.attach_x, lane_y}, QPointF{cable.attach_x, block.top()});

				//The tag: the name of the cable, and its type (4G2,5...)
				//in a box stuck to its right
			const auto tag_w{cable.name_width + cable.type_width};
			const auto tag_left{cable.attach_x - tag_w/2};
			const QRectF name_rect{tag_left, block.top(), cable.name_width, cable.tag_height};
			painter->setBrush(Qt::white);
			painter->drawRect(name_rect);
			painter->drawText(name_rect, Qt::AlignCenter, cable.name);
			if (cable.type_width > 0)
			{
				const QRectF type_rect{name_rect.right(), block.top(), cable.type_width, cable.tag_height};
				painter->drawRect(type_rect);
				painter->drawText(type_rect, Qt::AlignCenter, cable.type);
			}

				//The destination, under the tag
			if (!cable.destination.isEmpty())
			{
				const auto tag_bottom{block.top() + cable.tag_height};
				painter->drawLine(QPointF{cable.attach_x, tag_bottom}, QPointF{cable.attach_x, tag_bottom + 8});
				const QRectF dest_rect{block.left(), tag_bottom + 8, block.width(), block.bottom() - tag_bottom - 8};
				painter->drawText(dest_rect, Qt::AlignHCenter | Qt::AlignTop, cable.destination);
			}
			if (m_preview_draw) {
				painter->setPen(Qt::blue);
				painter->setBrush(Qt::NoBrush);
				painter->drawRect(block);
			}
			painter->restore();
		}
		painter->restore();

			//Draw the bridges
		for (const auto &points_ : qAsConst(bridges_anchor_points))
		{
			painter->save();
			QPen pen_{Qt::black};
			pen_.setWidth(2);
			painter->setPen(pen_);
			painter->drawPolyline(QPolygonF{points_});
			painter->restore();
		}

			//The terminals are not in the order of their number
		if (m_strip->warnUnordered() && !isOrdered())
		{
			painter->save();
			QPen pen_{Qt::black};
			painter->setPen(pen_);
			auto font_{m_pattern->font()};
			font_.setBold(true);
			painter->setFont(font_);
				//Written upward, at the left of the header
			const auto rect_{warningRect()};
			painter->translate(rect_.bottomLeft());
			painter->rotate(270);
			painter->drawText(QRectF{0, 0, rect_.height(), rect_.width()},
							  Qt::AlignCenter | Qt::TextDontClip,
							  QObject::tr("Attention : bornier non ordonné"));
			painter->restore();
		}
	}
}

QRectF TerminalStripDrawer::boundingRect() const
{
		//The wires of the top side are drawn above the strip, at y < 0
	const auto top_{belowZones().top()};
		//The warning of a strip not in order is at the left of the header
	const auto left_{(m_strip && m_strip->warnUnordered() && !isOrdered()) ? warningRect().left() : 0};
	return QRectF{left_, -top_, width() - left_, height() + top_};
}

void TerminalStripDrawer::setLayout(QSharedPointer<TerminalStripLayoutPattern> layout)
{
	m_pattern = layout;
}

bool TerminalStripDrawer::haveLayout() const
{
	return !m_pattern.isNull();
}

void TerminalStripDrawer::setPreviewDraw(bool draw) {
	m_preview_draw = draw;
}

void TerminalStripDrawer::setMouseHoverPos(const QPointF &pos)
{
	m_last_mouse_pos_in_xrefs_rect = m_united_xref_text_rect.contains(m_mouse_hover_pos);
	m_mouse_hover_pos = pos;
}

/**
 * @brief TerminalStripDrawer::mouseHoverXref
 * @return True if the mouse position (given through the function setMouseHoverPos)
 * hover the rect of a xref.
 */
bool TerminalStripDrawer::mouseHoverXref() const {
	return m_united_xref_text_rect.contains(m_mouse_hover_pos);
}

bool TerminalStripDrawer::needUpdate()
{
	if (mouseHoverXref()) {
		return true;
	} else if (m_last_mouse_pos_in_xrefs_rect) {
		return true;
	}
	return false;
}

/**
 * @brief TerminalStripDrawer::hoveredXref
 * @return the current terminal hovered by the mouse
 * in the xref bounding rectangle
 */
hoverTerminal TerminalStripDrawer::hoveredXref() const
{
	return m_hovered_xref;
}

/**
 * @brief TerminalStripDrawer::height
 * @return the height of the strip plus the room of the wire numbers
 */
qreal TerminalStripDrawer::height() const
{
	if (m_pattern) {
		const auto zones_{belowZones()};
		return stripHeight() + 6 + zones_.wire + zones_.arrival + zones_.core + cableLayout().height;
	}
	return 0;
}

/**
 * @brief TerminalStripDrawer::drawSymbol
 * Draw in @a rect the symbol of a terminal of type @a symbol,
 * along the vertical axis of the terminal. Nothing for a generic terminal.
 */
void TerminalStripDrawer::drawSymbol(QPainter *painter, TerminalSymbol symbol, const QRectF &rect) const
{
	if (symbol == TerminalSymbol::Generic) {
		return;
	}

	painter->save();
	auto pen_{painter->pen()};
	pen_.setWidthF(1);
	pen_.setColor(Qt::black);
	painter->setPen(pen_);
	painter->setBrush(Qt::NoBrush);

	const auto cx{rect.center().x()};
	const auto top{rect.top()};
	const auto bottom{rect.bottom()};
	const auto h{rect.height()};

	switch (symbol)
	{
		case TerminalSymbol::Fuse:
		{
				//A rectangle crossed by the wire
			painter->drawRect(QRectF{cx - 2.5, top + 1, 5, h - 2});
			painter->drawLine(QPointF{cx, top - 1}, QPointF{cx, bottom + 1});
			break;
		}
		case TerminalSymbol::Sectional:
		{
				//The wire with two bars across it
			painter->drawLine(QPointF{cx, top}, QPointF{cx, bottom});
			pen_.setWidthF(1.5);
			painter->setPen(pen_);
			painter->drawLine(QPointF{cx - 3.5, top + h*0.3}, QPointF{cx + 3.5, top + h*0.3});
			painter->drawLine(QPointF{cx - 3.5, top + h*0.7}, QPointF{cx + 3.5, top + h*0.7});
			break;
		}
		case TerminalSymbol::Diode:
		{
				//A white dot with a black outline (a black dot would look
				//like the point of a bridge)
			painter->setBrush(Qt::white);
			painter->drawEllipse(rect.center(), 3, 3);
			break;
		}
		case TerminalSymbol::Ground:
		{
				//The ground symbol: a stem and three bars
			const auto y0{top + h*0.45};
			painter->drawLine(QPointF{cx, top}, QPointF{cx, y0});
			painter->drawLine(QPointF{cx - 5, y0}, QPointF{cx + 5, y0});
			painter->drawLine(QPointF{cx - 3.2, y0 + 2.5}, QPointF{cx + 3.2, y0 + 2.5});
			painter->drawLine(QPointF{cx - 1.4, y0 + 5}, QPointF{cx + 1.4, y0 + 5});
			break;
		}
		default:
			break;
	}
	painter->restore();
}

/**
 * @brief TerminalStripDrawer::belowZones
 * @return the height of each zone drawn under the strip, 0 for a zone
 * not used by any terminal of the strip
 */
BelowZones TerminalStripDrawer::belowZones() const
{
	BelowZones zones_;
	if (!m_pattern || !m_strip) {
		return zones_;
	}
	for (const auto &physical_t : m_strip->physicalTerminal())
	{
		for (const auto &real_t : physical_t->realTerminals())
		{
			if (!real_t) {
				continue;
			}
			if (!real_t->conductor().isEmpty()) zones_.wire    = m_pattern->m_wire_text_height;
			if (!real_t->arrival().isEmpty())   zones_.arrival = m_pattern->m_arrival_text_height;
			if (!real_t->cableWire().isEmpty()) zones_.core    = m_pattern->m_core_text_height;
			if (!real_t->cable().isEmpty())     zones_.cable   = m_pattern->m_cable_height;
			if (!real_t->conductorTop().isEmpty()) zones_.top_wire    = m_pattern->m_wire_text_height;
			if (!real_t->arrivalTop().isEmpty())   zones_.top_arrival = m_pattern->m_arrival_text_height;
		}
	}
	return zones_;
}

/**
 * @brief TerminalStripDrawer::stripHeight
 * @return the height of the strip itself (header, spacer and terminals)
 */
qreal TerminalStripDrawer::stripHeight() const
{
	if (m_pattern)
	{
		auto height_{m_pattern->m_header_rect.y() + m_pattern->m_header_rect.height()};

		height_ = std::max(height_, m_pattern->m_spacer_rect.y() + m_pattern->m_spacer_rect.height());

		for (const auto &rect : m_pattern->m_terminal_rect) {
			height_ = std::max(height_, rect.y() + rect.height());
		}

		return height_;
	}

	return 0;
}

qreal TerminalStripDrawer::width() const
{
    if (m_pattern)
    {
        qreal width_{m_pattern->m_header_rect.width() + m_pattern->m_spacer_rect.width()};

		if (m_strip)
		{
			//Loop over physical terminals
			for (const auto &physical_t : m_strip->physicalTerminal())
			{
				//Get the good offset according to how many level have the current physical terminal
				const QVector<QSharedPointer<AbstractRealTerminalInterface>> real_terminal_vector{physical_t->realTerminals()};
				const auto real_t_count{real_terminal_vector.size()};
				const auto offset_{4 - real_t_count};

				//Loop over real terminals
				for (auto i=0 ; i<real_t_count ; ++i)
				{
					const auto index_ = offset_ + i;
					if (index_ >= 4) {
						break;
					}

					width_ += m_pattern->m_terminal_rect[index_].width();
				}
			}
		}

			//The tags of the cables can go past the last terminal
		for (const auto &cable_ : cableLayout().cables) {
			width_ = qMax(width_, cable_.block.right() + 2);
		}


		return width_;
	}

	return 0;
}

/**
 * @brief TerminalStripDrawer::cableLayout
 * @return where the cables are drawn under the strip. A cable joins all
 * the wires of its terminals, even if other terminals are between them.
 * Cables whose bars overlap get each their own level, and the tags are
 * put in rows so that no tag, destination or tag line crosses another.
 * The positions are from the top of the cable zone.
 */
CableLayout TerminalStripDrawer::cableLayout() const
{
	CableLayout layout_;
	if (!m_pattern || !m_strip) {
		return layout_;
	}

		//The wires of each cable, in the order of the strip
	qreal x_offset{m_pattern->m_header_rect.width() + m_pattern->m_spacer_rect.width()};
	QHash<QString, int> index_of;
	for (const auto &physical_t : m_strip->physicalTerminal())
	{
		const auto real_terminals{physical_t->realTerminals()};
		const auto offset_{4 - real_terminals.size()};
		for (auto i = 0 ; i < real_terminals.size() ; ++i)
		{
			const auto index_ = offset_ + i;
			if (index_ >= 4) {
				break;
			}
			const auto width_{m_pattern->m_terminal_rect[index_].width()};
			const auto real_t{real_terminals.at(i)};
			if (real_t && !real_t->cable().isEmpty())
			{
				const auto name_{real_t->cable()};
				if (!index_of.contains(name_)) {
					index_of.insert(name_, layout_.cables.size());
					CableLayout::Cable cable_;
					cable_.name = name_;
					layout_.cables.append(cable_);
				}
				auto &cable_{layout_.cables[index_of.value(name_)]};
				cable_.wires_x.append(x_offset + width_/2);
				if (cable_.type.isEmpty()) {
					cable_.type = real_t->cableType();
				}
				if (cable_.destination.isEmpty()) {
					cable_.destination = real_t->cableDestination();
				}
			}
			x_offset += width_;
		}
	}
	if (layout_.cables.isEmpty()) {
		return layout_;
	}

		//Levels of the bars: a cable whose bar overlaps the bar of
		//another one goes one level lower
	QVector<qreal> lanes_right;
	for (auto &cable_ : layout_.cables)
	{
		cable_.x1 = *std::min_element(cable_.wires_x.cbegin(), cable_.wires_x.cend());
		cable_.x2 = *std::max_element(cable_.wires_x.cbegin(), cable_.wires_x.cend());
		int lane_{0};
		while (lane_ < lanes_right.size() && lanes_right.at(lane_) > cable_.x1 - 4) {
			++lane_;
		}
		if (lane_ == lanes_right.size()) {
			lanes_right.append(cable_.x2);
		} else {
			lanes_right[lane_] = cable_.x2;
		}
		cable_.lane = lane_;
	}
	layout_.lanes = lanes_right.size();

		//Size of the tags
	const QFontMetricsF metrics{m_pattern->font()};
	const auto text_h{metrics.height()};
	bool has_destination{false};
	for (auto &cable_ : layout_.cables)
	{
		cable_.tag_height = text_h + 4;
		cable_.name_width = metrics.horizontalAdvance(cable_.name) + 8;
		cable_.type_width = cable_.type.isEmpty() ? 0 : metrics.horizontalAdvance(cable_.type) + 8;
		if (!cable_.destination.isEmpty()) {
			has_destination = true;
		}
	}
	const auto row_h{text_h + 4 + (has_destination ? 8 + text_h + 2 : 0) + 4};
	layout_.tags_top = 6 + (layout_.lanes - 1) * layout_.lane_gap + 8;

		//Rows of tags: each tag goes in the first row where it doesn't
		//touch another tag, and where its line from the bar doesn't
		//cross a tag of an upper row. Tags placed later must not cover
		//the line of a lower tag either.
	struct Placed { qreal left; qreal right; int row; qreal line_x; };
	QVector<Placed> placed;
	int rows_{0};
	for (auto &cable_ : layout_.cables)
	{
		const auto tag_w{cable_.name_width + cable_.type_width};
		const auto dest_w{cable_.destination.isEmpty() ? 0 : metrics.horizontalAdvance(cable_.destination) + 4};
		const auto block_w{qMax(tag_w, dest_w)};

			//Where the tag can hang: the middle of the bar first, then
			//each wire of the cable
		QVector<qreal> candidates{(cable_.x1 + cable_.x2)/2};
		for (const auto x : qAsConst(cable_.wires_x)) {
			candidates.append(x);
		}

		const auto fits = [&](qreal line_x, int row) {
			const auto left_{line_x - block_w/2};
			const auto right_{line_x + block_w/2};
			for (const auto &other : qAsConst(placed))
			{
					//Same row: the blocks must not touch
				if (other.row == row && left_ < other.right + 4 && right_ > other.left - 4) {
					return false;
				}
					//Upper row: our line must not go through it
				if (other.row < row && line_x > other.left - 2 && line_x < other.right + 2) {
					return false;
				}
					//Lower row: we must not cover its line
				if (other.row > row && other.line_x > left_ - 2 && other.line_x < right_ + 2) {
					return false;
				}
			}
			return true;
		};

		int row_{-1};
		qreal line_x_{candidates.first()};
		for (int r = 0 ; r <= rows_ + layout_.cables.size() && row_ < 0 ; ++r) {
			for (const auto x : qAsConst(candidates)) {
				if (fits(x, r)) {
					row_ = r;
					line_x_ = x;
					break;
				}
			}
		}
		if (row_ < 0) {
			row_ = rows_;
		}
		rows_ = qMax(rows_, row_ + 1);
		placed.append(Placed{line_x_ - block_w/2, line_x_ + block_w/2, row_, line_x_});

		cable_.attach_x = line_x_;
		const auto block_h{text_h + 4 + (cable_.destination.isEmpty() ? 0 : 8 + text_h + 2)};
		cable_.block = QRectF{line_x_ - block_w/2,
							  layout_.tags_top + row_ * row_h,
							  block_w, block_h};
	}

	layout_.height = layout_.tags_top + rows_ * row_h;
	return layout_;
}

/**
 * @brief TerminalStripDrawer::isOrdered
 * @return false if the numbers of the terminals don't go up along the
 * strip (1, 5, 2, 6...). Labels without number are not checked.
 */
bool TerminalStripDrawer::isOrdered() const
{
	if (!m_strip) {
		return true;
	}
	qint64 last_{-1};
	QRegularExpression number_re{QStringLiteral("(\\d+)")};
	for (const auto &physical_t : m_strip->physicalTerminal())
	{
		const auto real_terminals{physical_t->realTerminals()};
		if (real_terminals.isEmpty() || !real_terminals.first()) {
			continue;
		}
		const auto match_{number_re.match(real_terminals.first()->label())};
		if (!match_.hasMatch()) {
			continue;
		}
		const auto number_{match_.captured(1).toLongLong()};
		if (number_ < last_) {
			return false;
		}
		last_ = number_;
	}
	return true;
}

/**
 * @brief TerminalStripDrawer::warningRect
 * @return where the warning of a strip not in order is written: at the
 * left of the header, upward, along the height of the strip.
 */
QRectF TerminalStripDrawer::warningRect() const
{
	if (!m_pattern || !m_strip) {
		return QRectF();
	}
	auto font_{m_pattern->font()};
	font_.setBold(true);
	const QFontMetricsF metrics{font_};
	const auto text_h{metrics.height()};
	return QRectF{-6 - text_h, 0, text_h, stripHeight()};
}

} //End namespace TerminalStripDrawer
