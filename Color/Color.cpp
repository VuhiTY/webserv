/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Color.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nroussel <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/31 11:33:41 by nroussel          #+#    #+#             */
/*   Updated: 2025/10/31 16:01:19 by nroussel         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Color.hpp"

C& C::operator=(const C&) { return (*this); }
C::~C() {}

//quick box
std::string C::box(char input)
{
	std::ostringstream oss;
	oss << y << "[" << input << "]" << e;
	return oss.str();
}

// Dynamic color generators (8-bit or 24-bit)
std::string C::fG(int code)
{
	std::ostringstream oss;
	oss << ESC << "38;5;" << code << "m";
	return oss.str();
}

std::string C::bG(int code)
{
	std::ostringstream oss;
	oss << ESC << "48;5;" << code << "m";
	return oss.str();
}

std::string C::rgb(int r, int g, int b)
{
	std::ostringstream oss;
	oss << ESC << "38;2;" << r << ";" << g << ";" << b << "m";
	return oss.str();
}

std::string C::bG_rgb(int r, int g, int b)
{
	std::ostringstream oss;
	oss << ESC << "48;2;" << r << ";" << g << ";" << b << "m";
	return oss.str();
}

// =============================
// Definitions
// =============================
const std::string C::ESC  = "\033[";

// Reset / End
const std::string C::e    = "\033[0m";

// Styles
const std::string C::bold      = "\033[1m";
const std::string C::dim       = "\033[2m";
const std::string C::italic    = "\033[3m";
const std::string C::underline = "\033[4m";
const std::string C::bright    = "\033[97m";

// Foreground normal
const std::string C::k = "\033[30m";
const std::string C::r = "\033[31m";
const std::string C::g = "\033[32m";
const std::string C::y = "\033[33m";
const std::string C::b = "\033[34m";
const std::string C::m = "\033[35m";
const std::string C::c = "\033[36m";
const std::string C::w = "\033[37m";

// Foreground bright
const std::string C::r1 = "\033[91m";
const std::string C::g1 = "\033[92m";
const std::string C::y1 = "\033[93m";
const std::string C::b1 = "\033[94m";
const std::string C::m1 = "\033[95m";
const std::string C::c1 = "\033[96m";
const std::string C::w1 = "\033[97m";

// Foreground dark
const std::string C::r0 = "\033[2;31m";
const std::string C::g0 = "\033[2;32m";
const std::string C::y0 = "\033[2;33m";
const std::string C::b0 = "\033[2;34m";
const std::string C::m0 = "\033[2;35m";
const std::string C::c0 = "\033[2;36m";
const std::string C::w0 = "\033[2;37m";

// Background normal
const std::string C::bk = "\033[40m";
const std::string C::br = "\033[41m";
const std::string C::bg = "\033[42m";
const std::string C::by = "\033[43m";
const std::string C::bb = "\033[44m";
const std::string C::bm = "\033[45m";
const std::string C::bc = "\033[46m";
const std::string C::bw = "\033[47m";

// Background bright
const std::string C::br1 = "\033[101m";
const std::string C::bg1 = "\033[102m";
const std::string C::by1 = "\033[103m";
const std::string C::bb1 = "\033[104m";
const std::string C::bm1 = "\033[105m";
const std::string C::bc1 = "\033[106m";
const std::string C::bw1 = "\033[107m";

// Background dark (dimmed)
const std::string C::br0 = "\033[2;41m";
const std::string C::bg0 = "\033[2;42m";
const std::string C::by0 = "\033[2;43m";
const std::string C::bb0 = "\033[2;44m";
const std::string C::bm0 = "\033[2;45m";
const std::string C::bc0 = "\033[2;46m";
const std::string C::bw0 = "\033[2;47m";

//specials
const std::string C::x = "\033[31m[X]\033[0m";
const std::string C::v = "\033[32m[V]\033[0m";