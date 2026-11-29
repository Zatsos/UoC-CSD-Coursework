package servlets;

import database.tables.EditPetKeepersTable;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.ServletException;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;
import java.io.IOException;

import mainClasses.*;
import com.google.gson.Gson;
import java.io.PrintWriter;
import java.sql.SQLException;
import java.util.logging.Level;
import java.util.logging.Logger;
import database.tables.EditPetOwnersTable;

@WebServlet(name = "GetPetOwner", value = "/GetPetOwner")
public class GetPetOwner extends HttpServlet {
    @SuppressWarnings("DuplicatedCode")
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {

    }

    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        StringBuilder sb = new StringBuilder();
        String s;
        while ((s = request.getReader().readLine()) != null) {
            sb.append(s);
        }
        String jsonData = sb.toString();
        Gson gson = new Gson();
        PetOwner newPetOwner = gson.fromJson(jsonData, PetOwner.class);

        String username = newPetOwner.getUsername();
        String email = newPetOwner.getEmail();
        String password = newPetOwner.getPassword();
        String firstname,lastname,birthdate,gender,job,country,city,address,telephone,personalpage;
        double lat,lon;

        firstname=newPetOwner.getFirstname();
        lastname=newPetOwner.getLastname();
        birthdate=newPetOwner.getBirthdate();
        gender=newPetOwner.getGender();
        job=newPetOwner.getJob();
        country=newPetOwner.getCountry();
        city=newPetOwner.getCity();
        address=newPetOwner.getAddress();
        lat=newPetOwner.getLat();
        lon=newPetOwner.getLon();
        telephone=newPetOwner.getTelephone();
        personalpage=newPetOwner.getPersonalpage();

        System.out.println(username);
        System.out.println(email);
        System.out.println(password);
        System.out.println(firstname);
        System.out.println(lastname);
        System.out.println(birthdate);
        System.out.println(gender);
        System.out.println(job);
        System.out.println(country);
        System.out.println(city);
        System.out.println(lat);
        System.out.println(lon);
        System.out.println(address);
        System.out.println(telephone);
        System.out.println(personalpage);

        EditPetOwnersTable temp= new EditPetOwnersTable();
        try {
            temp.addNewPetOwner(newPetOwner);
        } catch (ClassNotFoundException e) {
            throw new RuntimeException(e);
        }

        response.setContentType("application/json");
        response.setCharacterEncoding("UTF-8");
        response.getWriter().write("{\"status\":\"success\"}");
    }
}