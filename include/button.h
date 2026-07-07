#ifndef BUTTON_H
#define BUTTON_H

#include <SFML/Graphics.hpp>

namespace sf {
class Button : public sf::Drawable
{
private:
	sf::RectangleShape _button;
	sf::Text _text;
	sf::Color _hover_color;
	sf::Color _default_color;

	virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const;
public:
	Button(sf::Vector2f size,
           const sf::Color& bgColor, 
		   const std::string& text,
           const sf::Font& font,
           const sf::Color& textColor);

	void detectHover(const float pos_x = -1, const float pos_y = -1);

	void setPosition(sf::Vector2f pos);
	void setBackgroundColor(const sf::Color& color);
	void setHoverColor(const sf::Color& color);
	void setTextColor(const sf::Color& color);
	void setString(const std::string& string);
	
	std::string getString() const;
	sf::Vector2f getPosition() const;
	const sf::Color& getBackgroundColor() const;
	sf::FloatRect getGlobalBounds() const;
};
}

#endif // BUTTON_H