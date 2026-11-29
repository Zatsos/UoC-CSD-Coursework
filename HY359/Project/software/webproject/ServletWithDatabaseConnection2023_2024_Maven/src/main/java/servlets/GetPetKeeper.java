/*
 * To change this license header, choose License Headers in Project Properties.
 * To change this template file, choose Tools | Templates
 * and open the template in the editor.
 */
package servlets;

import com.google.gson.Gson;
import database.tables.EditPetKeepersTable;

import java.io.IOException;
import java.io.PrintWriter;
import java.sql.SQLException;
import java.util.logging.Level;
import java.util.logging.Logger;

import database.tables.EditPetOwnersTable;
import jakarta.servlet.ServletException;
import jakarta.servlet.annotation.WebServlet;
import jakarta.servlet.http.HttpServlet;
import jakarta.servlet.http.HttpServletRequest;
import jakarta.servlet.http.HttpServletResponse;
import mainClasses.PetKeeper;
import mainClasses.PetOwner;

/**
 *
 * @author micha
 */
@WebServlet(name = "GetPetKeeper", value = "/GetPetKeeper")
public class GetPetKeeper extends HttpServlet {

    /**
     * Processes requests for both HTTP <code>GET</code> and <code>POST</code>
     * methods.
     *
     * @param request servlet request
     * @param response servlet response
     * @throws ServletException if a servlet-specific error occurs
     * @throws IOException if an I/O error occurs
     */
    protected void processRequest(HttpServletRequest request, HttpServletResponse response)
            throws ServletException, IOException, SQLException, ClassNotFoundException {
        //
    }

    // <editor-fold defaultstate="collapsed" desc="HttpServlet methods. Click on the + sign on the left to edit the code.">
    /**
     * Handles the HTTP <code>GET</code> method.
     *
     * @param request servlet request
     * @param response servlet response
     * @throws ServletException if a servlet-specific error occurs
     * @throws IOException if an I/O error occurs
     */
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        response.setContentType("text/html;charset=UTF-8");
        String username=request.getParameter("username");
        String password=request.getParameter("password");
        try (PrintWriter out = response.getWriter()) {
            EditPetKeepersTable eut = new EditPetKeepersTable();
            PetKeeper su = eut.databaseToPetKeepers(username, password);
            if(su==null){
                response.setStatus(403);
            }
            else{
                String json = eut.petKeeperToJSON(su);
                out.println(json);
                response.setStatus(200);
            }
        } catch (SQLException ex) {
            Logger.getLogger(GetPetKeeper.class.getName()).log(Level.SEVERE, null, ex);
        } catch (ClassNotFoundException ex) {
            Logger.getLogger(GetPetKeeper.class.getName()).log(Level.SEVERE, null, ex);
        }
    }

    /**
     * Handles the HTTP <code>POST</code> method.
     *
     * @param request servlet request
     * @param response servlet response
     * @throws ServletException if a servlet-specific error occurs
     * @throws IOException if an I/O error occurs
     */
    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response)
            throws ServletException, IOException {
        StringBuilder sb = new StringBuilder();
        String s;
        while ((s = request.getReader().readLine()) != null) {
            sb.append(s);
        }
        String jsonData = sb.toString();
        Gson gson = new Gson();
        PetKeeper newPetKeeper = gson.fromJson(jsonData, PetKeeper.class);

        String username = newPetKeeper.getUsername();
        String email = newPetKeeper.getEmail();
        String password = newPetKeeper.getPassword();
        String firstname,lastname,birthdate,gender,job,country,city,address,telephone,personalpage;
        String property,propertydescription,catkeeper,dogkeeper;
        int catprice,dogprice;
        double lat,lon;

        firstname=newPetKeeper.getFirstname();
        lastname=newPetKeeper.getLastname();
        birthdate=newPetKeeper.getBirthdate();
        gender=newPetKeeper.getGender();
        job=newPetKeeper.getJob();
        country=newPetKeeper.getCountry();
        city=newPetKeeper.getCity();
        address=newPetKeeper.getAddress();
        lat=newPetKeeper.getLat();
        lon=newPetKeeper.getLon();
        telephone=newPetKeeper.getTelephone();
        personalpage=newPetKeeper.getPersonalpage();
        property=newPetKeeper.getProperty();
        propertydescription=newPetKeeper.getPropertydescription();
        catkeeper=newPetKeeper.getCatkeeper();
        dogkeeper=newPetKeeper.getDogkeeper();
        catprice=newPetKeeper.getCatprice();
        dogprice=newPetKeeper.getDogprice();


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
        System.out.println(property);
        System.out.println(propertydescription);
        System.out.println(catkeeper);
        System.out.println(dogkeeper);
        System.out.println(catprice);
        System.out.println(dogprice);

        EditPetKeepersTable temp= new EditPetKeepersTable();
        try {
            temp.addNewPetKeeper(newPetKeeper);
        } catch (ClassNotFoundException e) {
            throw new RuntimeException(e);
        }

        response.setContentType("application/json");
        response.setCharacterEncoding("UTF-8");
        response.getWriter().write("{\"status\":\"success\"}");
    }

    /**
     * Returns a short description of the servlet.
     *
     * @return a String containing servlet description
     */
    @Override
    public String getServletInfo() {
        return "Short description";
    }// </editor-fold>

}
