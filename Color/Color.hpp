/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Color.hpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: nroussel <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/10/31 11:06:06 by nroussel          #+#    #+#             */
/*   Updated: 2025/10/31 15:57:31 by nroussel         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once
#include <iostream>
#include <sstream>
#include <string>

class C
{
private:
    C();
    C(const C&);
    C& operator=(const C&);
    ~C();
public:
    // Base escape sequence
    static const std::string ESC;

    // Reset / end
    static const std::string e;

    // Text styles
    static const std::string bold;
    static const std::string italic;
    static const std::string underline;
    static const std::string dim;     // dark
    static const std::string bright;  // light

    // Foreground colors (normal)
    static const std::string k;
    static const std::string r;
    static const std::string g;
    static const std::string y;
    static const std::string b;
    static const std::string m;
    static const std::string c;
    static const std::string w;

    // Foreground: light/bright variants
    static const std::string r1;
    static const std::string g1;
    static const std::string y1;
    static const std::string b1;
    static const std::string m1;
    static const std::string c1;
    static const std::string w1;

    // Foreground: dark/dim variants
    static const std::string r0;
    static const std::string g0;
    static const std::string y0;
    static const std::string b0;
    static const std::string m0;
    static const std::string c0;
    static const std::string w0;

    // Background colors (normal)
    static const std::string bk;
    static const std::string br;
    static const std::string bg;
    static const std::string by;
    static const std::string bb;
    static const std::string bm;
    static const std::string bc;
    static const std::string bw;

    // Background: bright/light variants
    static const std::string br1;
    static const std::string bg1;
    static const std::string by1;
    static const std::string bb1;
    static const std::string bm1;
    static const std::string bc1;
    static const std::string bw1;

    // Background: dark/dim variants
    static const std::string br0;
    static const std::string bg0;
    static const std::string by0;
    static const std::string bb0;
    static const std::string bm0;
    static const std::string bc0;
    static const std::string bw0;

	//specials
	static const std::string x;
	static const std::string v;

    // Dynamic color generators (8-bit or 24-bit)
	static std::string box(char input);
    static std::string fG(int code);
    static std::string bG(int code);
    static std::string rgb(int r, int g, int b);
    static std::string bG_rgb(int r, int g, int b);
};