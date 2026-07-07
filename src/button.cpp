#include <button.h>
#include <iostream>

void sf::Button::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
	target.draw(_button, states);
	target.draw(_text, states);
}

sf::Button::Button(sf::Vector2f size, 
                   const sf::Color& bgColor,
	               const std::string& text, 
                   const sf::Font& font, 
                   const sf::Color& textColor)
	: _button(size)
	, _text(text, font, 18)
	, _hover_color({ 141, 79, 215 })
	, _default_color(bgColor)
{
	_button.setFillColor(bgColor);
	_text.setFillColor(textColor);
}

void sf::Button::detectHover(const float pos_x, const float pos_y)
{
	if (getGlobalBounds().contains({ pos_x, pos_y }))
    {
		_button.setFillColor(_hover_color);
    } 
    else
    {
		_button.setFillColor(_default_color);
    }
}

void sf::Button::setPosition(sf::Vector2f pos)
{
	_button.setPosition(pos);
	_text.setPosition(
		(pos.x + _button.getGlobalBounds().width / 2.0f) -
			_text.getGlobalBounds().width / 2.0f,
		(pos.y + _button.getGlobalBounds().height / 2.0f) -
			_text.getGlobalBounds().height / 2.0f
	);
}

void sf::Button::setBackgroundColor(const sf::Color& color)
{
	_button.setFillColor(color);
	_default_color = color;
}

void sf::Button::setHoverColor(const sf::Color& color)
{
	_hover_color = color;
}

void sf::Button::setTextColor(const sf::Color& color)
{
	_text.setFillColor(color);
}

void sf::Button::setString(const std::string &string)
{
	_text.setString(string);
}

std::string sf::Button::getString() const
{
    return _text.getString();
}

sf::Vector2f sf::Button::getPosition() const
{
	return _button.getPosition();
}

const sf::Color& sf::Button::getBackgroundColor() const
{
    return _button.getFillColor();
}

sf::FloatRect sf::Button::getGlobalBounds() const
{
	return _button.getGlobalBounds();
}


