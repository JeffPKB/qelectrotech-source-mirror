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
#ifndef TERMINALSTRIPDRAWER_H
#define TERMINALSTRIPDRAWER_H

#include <QPointer>

#include "properties/terminalstriplayoutpattern.h"

class QPainter;
class TerminalStrip;

namespace TerminalStripDrawer
{
	/**
	 * @brief The hoverTerminal struct
	 * Just a little struct use to know what is the physical and real terminal
	 * when the mouse hover the Xref string of a terminal.
	 * If mouse don't hover a Xref the value is set to -1;
	 */
	struct hoverTerminal{
		int physical{-1};
		int real{-1};
	};

    class AbstractBridgeInterface
    {
        public:
            AbstractBridgeInterface() {}
            virtual ~AbstractBridgeInterface() {}
            virtual QUuid uuid() const = 0;
    };

		//Symbol drawn in a terminal according to its type
	enum class TerminalSymbol { Generic, Fuse, Sectional, Diode, Ground };

		//Cables drawn under the strip: each cable joins all its wires,
		//even when they are not side by side
	struct CableLayout
	{
		struct Cable
		{
			QString name;
			QString type;
			QString destination;
			QVector<qreal> wires_x; ///< x of the wires of the cable
			qreal x1{0};            ///< left end of the bar
			qreal x2{0};            ///< right end of the bar
			int lane{0};            ///< level of the bar, for cables that cross
			qreal attach_x{0};      ///< where the tag hangs from the bar
			QRectF block;           ///< tag and destination, from the top of the zone
			qreal tag_height{0};
			qreal name_width{0};
			qreal type_width{0};
		};
		QVector<Cable> cables;
		int lanes{0};
		qreal lane_gap{6};
		qreal tags_top{0};  ///< top of the first row of tags, from the top of the zone
		qreal height{0};    ///< height of the whole cable zone
	};

		//Height of the zones drawn under the strip
	struct BelowZones
	{
		qreal wire{0};
		qreal arrival{0};
		qreal core{0};
		qreal cable{0};
			//Above the strip: wire number and arrival of the top side
		qreal top_wire{0};
		qreal top_arrival{0};
		qreal top() const { return (top_wire + top_arrival) > 0 ? top_wire + top_arrival + 6 : 0; }
	};

    class AbstractRealTerminalInterface
    {
        public:
            AbstractRealTerminalInterface() {}
            virtual ~AbstractRealTerminalInterface() {}
            virtual QString label() const = 0;
            virtual bool isBridged() const = 0;
            virtual AbstractBridgeInterface* bridge() const = 0;
			virtual QString xref() const = 0;
			virtual QString conductor() const { return QString(); }
			virtual QString cable() const { return QString(); }
			virtual QString cableWire() const { return QString(); }
			virtual QString cableDestination() const { return QString(); }
			virtual QString cableType() const { return QString(); }
			virtual QString arrival() const { return QString(); }
			virtual QString conductorTop() const { return QString(); }
			virtual QString arrivalTop() const { return QString(); }
			virtual TerminalSymbol symbol() const { return TerminalSymbol::Generic; }
    };

	class AbstractPhysicalTerminalInterface
	{
		public:
			AbstractPhysicalTerminalInterface() {}
			virtual ~AbstractPhysicalTerminalInterface() {}
			virtual QVector<QSharedPointer<AbstractRealTerminalInterface>> realTerminals() const = 0;
	};

	class AbstractTerminalStripInterface
	{
		public:
			AbstractTerminalStripInterface() {}
			virtual ~AbstractTerminalStripInterface() {}
			virtual QString installation() const = 0;
			virtual QString location() const = 0;
			virtual QString name() const = 0;
			virtual QVector<QSharedPointer<AbstractPhysicalTerminalInterface>> physicalTerminal() const = 0;
				/// Write a warning beside the strip when its terminals are not in order
			virtual bool warnUnordered() const { return false; }
	};

	class TerminalStripDrawer
	{
		public:
			TerminalStripDrawer(QSharedPointer<AbstractTerminalStripInterface> strip = QSharedPointer<AbstractTerminalStripInterface> { nullptr },
								QSharedPointer<TerminalStripLayoutPattern> layout = QSharedPointer<TerminalStripLayoutPattern>());

			void setStrip(QSharedPointer<AbstractTerminalStripInterface> strip);
			void paint(QPainter *painter);
			QRectF boundingRect() const;

			void setLayout(QSharedPointer<TerminalStripLayoutPattern> layout);
			bool haveLayout() const;

			void setPreviewDraw(bool draw = true);

			void setMouseHoverPos(const QPointF &pos);
			bool mouseHoverXref() const;
			bool needUpdate();
			hoverTerminal hoveredXref() const;

        private:
            qreal height() const;
            qreal stripHeight() const;
            BelowZones belowZones() const;
            CableLayout cableLayout() const;
            bool isOrdered() const;
            QRectF warningRect() const;
            void drawSymbol(QPainter *painter, TerminalSymbol symbol, const QRectF &rect) const;
            qreal width() const;

        private:
            QSharedPointer <AbstractTerminalStripInterface> m_strip;
            QSharedPointer<TerminalStripLayoutPattern> m_pattern;
            bool m_preview_draw { false };
			QPointF m_mouse_hover_pos;
			QRectF m_united_xref_text_rect;
			bool m_last_mouse_pos_in_xrefs_rect{false};
			hoverTerminal m_hovered_xref;
    };
}

#endif // TERMINALSTRIPDRAWER_H
